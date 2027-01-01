// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/log.h"
#include "mbpoll2/service-options.h"

#include <chrono>
#include <functional>
#include <memory>
#include <modbuspp.h>
#include <set>
#include <string>

namespace mbpoll {

  // A Modbus server or router in service
  class Service {
    public:
      // "stopped" becomes true when the user asks for the end
      Service (const ServiceSettings &settings, Log &log, std::function<bool()> stopped);

      // Reads the file, opens the link and answers the requests until the end. Throws if the
      // file is wrong, if the link cannot be opened, or if it is lost without "recovery-link".
      void run();

    private:
      const Modbus::Router *router() const;
      void configure();
      void checkSlaves() const;
      void logSettings();
      void onEvent (const Modbus::ServerEvent &event);
      bool isOwnLink (std::string name) const;
      void requestFailed (const std::string &reason);
      void logRepeatedFailures();

      const ServiceSettings &m_settings;
      Log &m_log;
      const std::function<bool()> m_stopped;
      const std::unique_ptr<Modbus::Server> m_server;
      bool m_hadEvent = false;          // during the last poll()
      std::string m_fatal;              // reason of the end
      std::set<std::string> m_lostLinks;

      // The same failure may happen at each request: it is not written each time
      std::string m_failure;
      int m_repeatedFailures = 0;
      std::chrono::steady_clock::time_point m_failureTime;
  };
}
