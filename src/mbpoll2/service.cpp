// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/service.h"
#include "core/files.h"
#include "core/number.h"
#include "core/version.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace mbpoll {

  namespace {

    constexpr long PollTime = 50; // ms, longest time before the end is seen

    // The callbacks of libmodbuspp are plain functions: they find their data in the server
    struct Watch {
      virtual ~Watch() = default;
      uint64_t requests = 0;
      int unansweredSlave = -1; // -1 once the slave has answered the request
    };
    struct WatchedServer : Modbus::Server, Watch {};
    struct WatchedRouter : Modbus::Router, Watch {};

    int beforeReply (Modbus::Message *request, Modbus::Device *server) {
      Watch &watch = dynamic_cast<Watch &> (*server);
      watch.requests++;
      watch.unansweredSlave = request->slave();
      return 0;
    }

    // Not called when the slave behind a router does not answer
    int afterReply (Modbus::Message *, Modbus::Device *server) {
      dynamic_cast<Watch &> (*server).unansweredSlave = -1;
      return 0;
    }

    std::unique_ptr<Modbus::Server> makeModbusServer (bool isRouter) {
      if (isRouter) {
        return std::make_unique<WatchedRouter>();
      }
      return std::make_unique<WatchedServer>();
    }

    struct WarningDiversion {
      WarningDiversion (Log &l, std::vector<std::string> &list) : log (l) { log.divertWarnings (&list); }
      ~WarningDiversion() { log.divertWarnings (nullptr); }
      WarningDiversion (const WarningDiversion &) = delete;
      WarningDiversion &operator= (const WarningDiversion &) = delete;
      Log &log;
    };

    // e.g. "/dev/ttyUSB0, 38400E1" or "*, port 1502"
    std::string linkText (Modbus::Device &device) {
      const std::string connection = device.connection();

      if (device.net() == Modbus::Tcp) {
        return (connection.empty() ? "*" : connection) + ", port " + device.settings();
      }
      const std::string gpio = device.rtu().rtsGpio();
      return connection + ", " + device.settings() + (gpio.empty() ? "" : ", RTS on " + gpio);
    }

    // Without a master, those of the server itself
    std::vector<int> slaveNumbers (const Modbus::Server &server, const Modbus::Device *master = nullptr) {
      std::vector<int> numbers;

      for (const auto &slave : server.slaves()) {
        if (!master || slave.second->device() == master) {
          numbers.push_back (slave.first);
        }
      }
      return numbers;
    }

    std::string slavesText (const Modbus::Server &server, const Modbus::Device *master = nullptr) {
      return "slaves " + toText (slaveNumbers (server, master));
    }
  }

  Service::Service (const ServiceSettings &settings, Log &log, std::function<bool()> stopped)
    : m_settings (settings), m_log (log), m_stopped (std::move (stopped)),
      m_file (absolutePath (settings.file)) {}

  const Modbus::Router *Service::router (const Modbus::Server &server) const {
    return m_settings.isRouter ? static_cast<const Modbus::Router *> (&server) : nullptr;
  }

  void Service::open() {
    m_log.write (LogLevel::Info, "mbpoll2 " MBPOLL_VERSION ", " + m_settings.file);
    m_server = makeServer ([this] (Modbus::Server & server) {
      server.setConfig (m_settings.file, m_settings.key);
    }, m_settings.file);
    m_configuration = Configuration::fromFile (m_file, m_settings.key);
    if (!m_server->open()) {
      throw std::runtime_error ("Cannot open the " + std::string (router() ? "router" : "server") +
                                ": " + m_server->openError());
    }
    logSettings();
  }

  void Service::run (const std::function<void()> &betweenRequests) {
    while (!m_stopped() && !m_isStopping && m_fatal.empty()) {
      Watch &watch = dynamic_cast<Watch &> (*m_server);

      m_hadEvent = false;
      watch.unansweredSlave = -1;
      // The departure of a client is also a failure of poll(), but it is an event
      if (m_server->poll (PollTime) < 0) {
        if (!m_hadEvent) {
          requestFailed (Modbus::Device::lastError());
        }
      }
      else if (watch.unansweredSlave >= 0) {
        requestFailed ("slave " + std::to_string (watch.unansweredSlave) + ": " +
                       Modbus::Device::lastError());
      }
      m_requests += watch.requests;
      watch.requests = 0;
      if (m_fatal.empty()) {
        betweenRequests();
      }
    }
    for (auto &failure : m_failures) {
      logRepeated (failure.first, failure.second);
    }
    m_server->close();
    if (!m_fatal.empty()) {
      throw std::runtime_error (m_fatal);
    }
    m_log.write (LogLevel::Info, "stopped");
  }

  // "origin" is for the messages: the name of the file, for example
  Service::ServerPointer Service::makeServer (const std::function<void (Modbus::Server &)> &configure,
      const std::string &origin) {
    ServerPointer server = makeModbusServer (m_settings.isRouter);

    configure (*server);
    checkSlaves (*server, origin);
    server->setEventHandler ([this] (const Modbus::ServerEvent &event) { onEvent (event); });
    for (const auto &slave : server->slaves()) {
      slave.second->setBeforeReplyCallback (beforeReply);
      slave.second->setAfterReplyCallback (afterReply);
    }

    // The log level decides, not the key "debug" of the file
    const bool debug = m_settings.logLevel == LogLevel::Debug;
    server->setDebug (debug);
    if (router (*server)) {
      for (const auto &master : router (*server)->masters()) {
        master.second->setDebug (debug);
      }
    }
    return server;
  }

  // The file of a router given to -S, or the opposite
  void Service::checkSlaves (const Modbus::Server &server, const std::string &origin) const {
    if (router (server) ? router (server)->masters().empty() : server.slaves().empty()) {
      throw std::runtime_error (origin + (router (server) ?
                                ": there is no master in it. For a server, use -S instead of -G" :
                                ": there is no slave in it. For a router, use -G instead of -S"));
    }
  }

  Configuration Service::parse (const std::string &text, const std::string &name) const {
    std::vector<std::string> ignored;
    const WarningDiversion diversion (m_log, ignored);

    makeModbusServer (m_settings.isRouter)->setConfigFromText (text, name);
    return Configuration (text, name);
  }

  std::vector<std::string> Service::restart() {
    return replace ([this] (Modbus::Server & server) { server.setConfig (m_file, m_settings.key); },
                    m_file, Configuration::fromFile (m_file, m_settings.key));
  }

  std::vector<std::string> Service::reconfigure (const Configuration &configuration) {
    return replace ([&] (Modbus::Server & server) { server.setConfigFromText (configuration.text()); },
                    "the new configuration", configuration);
  }

  std::vector<std::string> Service::replace (const std::function<void (Modbus::Server &)> &configure,
      const std::string &origin, const Configuration &configuration) {
    std::vector<std::string> warnings;
    ServerPointer next;
    {
      const WarningDiversion diversion (m_log, warnings);
      next = makeServer (configure, origin);
    }
    m_log.write (LogLevel::Info, "restarting with " + origin);
    for (const std::string &warning : warnings) {
      m_log.write (LogLevel::Warning, warning);
    }

    m_server->close(); // both may use the same port
    if (!next->open()) {
      const std::string reason = next->openError();

      m_log.write (LogLevel::Error, reason + ". Back to the previous configuration");
      if (!m_server->open()) {
        m_fatal = "Cannot open the link again: " + m_server->openError();
        throw std::runtime_error (reason + ", and the previous configuration does not work any more: " +
                                  m_server->openError());
      }
      m_clients = 0;
      throw std::runtime_error (reason + ". The previous configuration is used again");
    }
    m_server = std::move (next);
    m_configuration = configuration;
    m_lostLinks.clear();
    m_clients = 0;
    logSettings();
    return warnings;
  }

  void Service::saveConfiguration() const {
    m_configuration.save (m_file, m_settings.key);
    m_log.write (LogLevel::Info, "configuration saved in " + m_file);
  }

  nlohmann::json Service::status() const {
    const auto seconds = [] (std::chrono::system_clock::time_point time) {
      return std::chrono::duration_cast<std::chrono::seconds> (time.time_since_epoch()).count();
    };
    nlohmann::json s {{"type", router() ? "router" : "server"}, {"file", m_file},
      {"name", m_settings.key}, {"link", linkText (*m_server)},
      {"slaves", slaveNumbers (*m_server)}, {"lost-links", m_lostLinks}, {"clients", m_clients},
      {"requests", m_requests}, {"failed-requests", m_failedRequests}, {"start", seconds (m_start)},
      {"log", m_settings.logFile.empty() ? "" : absolutePath (m_settings.logFile)}};

    if (router()) {
      s["masters"] = nlohmann::json::array();
      for (const auto &master : router()->masters()) {
        s["masters"].push_back ({{"name", master.first}, {"link", linkText (*master.second)},
          {"slaves", slaveNumbers (*m_server, master.second.get())}});
      }
    }
    return s;
  }

  void Service::logSettings() {
    if (!router()) {
      m_log.write (LogLevel::Info, "server on " + linkText (*m_server) + ", " +
                   slavesText (*m_server));
      return;
    }
    m_log.write (LogLevel::Info, "router on " + linkText (*m_server));
    for (const auto &master : router()->masters()) {
      m_log.write (LogLevel::Info, slavesText (*m_server, master.second.get()) + " on " +
                   linkText (*master.second));
    }
  }

  void Service::onEvent (const Modbus::ServerEvent &event) {
    const std::string reason = event.reason.empty() ? "" : ": " + event.reason;

    m_hadEvent = true;
    switch (event.type) {
      case Modbus::ServerEvent::ClientConnected:
        m_clients++;
        m_log.write (LogLevel::Info, "client " + event.name + " connected");
        break;
      case Modbus::ServerEvent::ClientDisconnected:
        m_clients--;
        m_log.write (LogLevel::Info, "client " + event.name + " disconnected" + reason);
        break;
      case Modbus::ServerEvent::LinkLost:
        if (!m_server->recoveryLink() && isOwnLink (event.name)) {
          m_fatal = "Link lost: " + event.name + reason +
                    ". With \"recovery-link\": true, it would be opened again";
        }
        else {
          m_lostLinks.insert (event.name);
          m_log.write (LogLevel::Error, "link lost: " + event.name + reason);
        }
        break;
      case Modbus::ServerEvent::LinkRestored:
        m_lostLinks.erase (event.name);
        m_log.write (LogLevel::Info, "link restored: " + event.name);
        break;
    }
  }

  // Otherwise, it is that of a master of the router: the others still work
  bool Service::isOwnLink (std::string name) const {
    if (m_server->net() == Modbus::Rtu) {
      return name == m_server->connection();
    }
    // An IPv6 address is between brackets
    name.erase (std::remove_if (name.begin(), name.end(), [] (char c) { return c == '[' || c == ']'; }),
                name.end());
    const std::string host = m_server->connection();
    return name == (host.empty() ? "*" : host) + ":" + m_server->settings();
  }

  void Service::requestFailed (const std::string &reason) {
    const auto now = std::chrono::steady_clock::now();

    m_failedRequests++;
    if (!m_lostLinks.empty()) {
      m_log.write (LogLevel::Debug, "request failed: " + reason); // its reason is already written
      return;
    }
    const auto previous = m_failures.find (reason);
    if (previous != m_failures.end()) {
      if (now - previous->second.time < std::chrono::minutes (1)) {
        previous->second.repeated++;
        return;
      }
      logRepeated (reason, previous->second);
    }
    m_log.write (LogLevel::Warning, "request failed: " + reason);
    m_failures[reason].time = now;
  }

  void Service::logRepeated (const std::string &reason, Failure &failure) {
    if (failure.repeated > 0) {
      m_log.write (LogLevel::Warning, "request failed: " + reason + ", " +
                   std::to_string (failure.repeated) + " more times");
      failure.repeated = 0;
    }
  }
}
