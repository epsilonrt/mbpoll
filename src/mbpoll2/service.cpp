// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/service.h"
#include "core/number.h"
#include "core/version.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace mbpoll {

  namespace {

    constexpr long PollTime = 50; // ms, longest time before the end is seen

    std::unique_ptr<Modbus::Server> makeServer (bool isRouter) {
      return isRouter ? std::make_unique<Modbus::Router>() : std::make_unique<Modbus::Server>();
    }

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
    std::string slavesText (const Modbus::Server &server, const Modbus::Device *master = nullptr) {
      std::vector<int> numbers;

      for (const auto &slave : server.slaves()) {
        if (!master || slave.second->device() == master) {
          numbers.push_back (slave.first);
        }
      }
      return "slaves " + toText (numbers);
    }
  }

  Service::Service (const ServiceSettings &settings, Log &log, std::function<bool()> stopped)
    : m_settings (settings), m_log (log), m_stopped (std::move (stopped)),
      m_server (makeServer (settings.isRouter)) {}

  const Modbus::Router *Service::router() const {
    return m_settings.isRouter ? static_cast<const Modbus::Router *> (m_server.get()) : nullptr;
  }

  void Service::run() {
    m_log.write (LogLevel::Info, "mbpoll2 " MBPOLL_VERSION ", " + m_settings.file);
    configure();
    if (!m_server->open()) {
      throw std::runtime_error ("Cannot open the " + std::string (router() ? "router" : "server") +
                                ": " + m_server->openError());
    }
    logSettings();
    while (!m_stopped() && m_fatal.empty()) {
      m_hadEvent = false;
      // The departure of a client is also a failure of poll(), but it is an event
      if (m_server->poll (PollTime) < 0 && !m_hadEvent) {
        requestFailed (Modbus::Device::lastError());
      }
    }
    logRepeatedFailures();
    m_server->close();
    if (!m_fatal.empty()) {
      throw std::runtime_error (m_fatal);
    }
    m_log.write (LogLevel::Info, "stopped");
  }

  void Service::configure() {
    m_server->setConfig (m_settings.file, m_settings.key);
    checkSlaves();
    m_server->setEventHandler ([this] (const Modbus::ServerEvent &event) { onEvent (event); });

    // The log level decides, not the key "debug" of the file
    const bool debug = m_settings.logLevel == LogLevel::Debug;
    m_server->setDebug (debug);
    if (router()) {
      for (const auto &master : router()->masters()) {
        master.second->setDebug (debug);
      }
    }
  }

  // The file of a router given to -S, or the opposite
  void Service::checkSlaves() const {
    if (router() ? router()->masters().empty() : m_server->slaves().empty()) {
      throw std::runtime_error (m_settings.file + (router() ?
                                ": there is no master in it. For a server, use -S instead of -G" :
                                ": there is no slave in it. For a router, use -G instead of -S"));
    }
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
        m_log.write (LogLevel::Info, "client " + event.name + " connected");
        break;
      case Modbus::ServerEvent::ClientDisconnected:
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

    if (!m_lostLinks.empty()) {
      m_log.write (LogLevel::Debug, "request failed: " + reason); // its reason is already written
      return;
    }
    if (reason == m_failure && now - m_failureTime < std::chrono::minutes (1)) {
      m_repeatedFailures++;
      return;
    }
    logRepeatedFailures();
    m_log.write (LogLevel::Warning, "request failed: " + reason);
    m_failure = reason;
    m_failureTime = now;
  }

  void Service::logRepeatedFailures() {
    if (m_repeatedFailures > 0) {
      m_log.write (LogLevel::Warning, "request failed: " + m_failure + ", " +
                   std::to_string (m_repeatedFailures) + " more times");
      m_repeatedFailures = 0;
    }
  }
}
