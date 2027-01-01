// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/configuration.h"
#include "mbpoll2/log.h"
#include "mbpoll2/service-options.h"

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <modbuspp.h>
#include <set>
#include <string>
#include <vector>

namespace mbpoll {

  // A Modbus server or router in service
  class Service {
    public:
      // "stopped" becomes true when the user asks for the end
      Service (const ServiceSettings &settings, Log &log, std::function<bool()> stopped);

      // Reads the file and opens the link. Throws if the file is wrong, or if the link cannot be
      // opened.
      void open();

      // Answers the requests until the end, and calls this function between two of them. Throws
      // if the link is lost without "recovery-link".
      void run (const std::function<void()> &betweenRequests);

      // ---- Only between two requests ----
      Modbus::Server &server() { return *m_server; }
      nlohmann::json status() const;
      std::string file() const { return m_file; }
      const Configuration &configuration() const { return m_configuration; }

      // Checks a whole text, which may describe several objects. The warnings come later.
      Configuration parse (const std::string &text, const std::string &name) const;

      // Close the link and open it again, with the file or with another configuration, which is
      // checked before. If the link cannot be opened, the previous configuration comes back and
      // the reason is thrown. They return the warnings.
      std::vector<std::string> restart();
      std::vector<std::string> reconfigure (const Configuration &configuration);

      void saveConfiguration() const;
      void stop() { m_isStopping = true; }

    private:
      using ServerPointer = std::unique_ptr<Modbus::Server>;
      struct Failure {
        int repeated = 0; // since it was written
        std::chrono::steady_clock::time_point time;
      };

      const Modbus::Router *router() const { return router (*m_server); }
      const Modbus::Router *router (const Modbus::Server &server) const;
      ServerPointer makeServer (const std::function<void (Modbus::Server &)> &configure,
                                const std::string &origin);
      void checkSlaves (const Modbus::Server &server, const std::string &origin) const;
      std::vector<std::string> replace (const std::function<void (Modbus::Server &)> &configure,
                                        const std::string &origin, const Configuration &configuration);
      void logSettings();
      void onEvent (const Modbus::ServerEvent &event);
      bool isOwnLink (std::string name) const;
      void requestFailed (const std::string &reason);
      void logRepeated (const std::string &reason, Failure &failure);

      const ServiceSettings &m_settings;
      Log &m_log;
      const std::function<bool()> m_stopped;
      const std::string m_file; // whatever the current directory becomes
      ServerPointer m_server;
      Configuration m_configuration;
      bool m_isStopping = false;
      bool m_hadEvent = false;          // during the last poll()
      std::string m_fatal;              // reason of the end
      std::set<std::string> m_lostLinks;

      const std::chrono::system_clock::time_point m_start = std::chrono::system_clock::now();
      int m_clients = 0;
      uint64_t m_requests = 0, m_failedRequests = 0;

      // The same failure may happen at each request: it is not written each time
      std::map<std::string, Failure> m_failures;
  };
}
