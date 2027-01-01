// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/log.h"

#include <memory>
#include <popl.hpp>
#include <string>
#include <vector>

namespace mbpoll {

  class MasterOptions;

  // The server or the router to run, once the command line is checked
  struct ServiceSettings {
    bool isRouter = false;
    bool isForeground = false;
    std::string file;
    std::string key;     // name of the object in the file, empty if there is only one
    std::string logFile; // empty: standard error, or that of the registry in the background
    LogLevel logLevel = LogLevel::Info;
  };

  // The options of mbpoll2 as a server or as a router
  class ServiceOptions {
    public:
      void addTo (popl::OptionParser &parser);

      // True with -S or -G
      bool isSet() const;

      // Throws a SyntaxError if an option only makes sense with -S or -G
      void checkUnused() const;

      // Checks the options and the other argument, the key. Those of the master are refused.
      // Throws a SyntaxError.
      ServiceSettings settings (const std::vector<std::string> &arguments,
                                const MasterOptions &masterOptions) const;

    private:
      LogLevel logLevel (const MasterOptions &masterOptions) const;

      std::shared_ptr<popl::Value<std::string>> m_server, m_router, m_logFile, m_logLevel;
      std::shared_ptr<popl::Switch> m_foreground;
  };
}
