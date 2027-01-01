// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/service-options.h"
#include "core/number.h"
#include "core/syntax-error.h"
#include "mbpoll2/master-options.h"

#include <initializer_list>

namespace mbpoll {

  void ServiceOptions::addTo (popl::OptionParser &parser) {
    const auto text = [&parser] (const char *s, const char *l, const char *help) {
      return parser.add<popl::Value<std::string>> (s, l, help);
    };

    m_server = text ("S", "server", "run the Modbus server described by this JSON file. If it\n"
                     "describes several objects, the name of the server follows:\n"
                     "-S file.json name");
    m_router = text ("G", "router", "run the Modbus router described by this JSON file, as -S");
    m_foreground = parser.add<popl::Switch> ("f", "foreground",
                   "-S, -G: stay in the foreground, until Ctrl-C. Otherwise,\n"
                   "the command returns once the port is open, and displays the\n"
                   "number of the server for mbpollctl");
    m_logFile = text ("", "log-file", "-S, -G: add the log to this file. Otherwise, it goes to the\n"
                      "standard error with -f, or to a file of 1 MB at most,\n"
                      "displayed by mbpollctl log");
    m_logLevel = text ("", "log-level", "-S, -G: error, warning, info (by default) or debug, with\n"
                       "the exchanged frames. -q is the same as warning, -v as debug");
  }

  bool ServiceOptions::isSet() const {
    return m_server->is_set() || m_router->is_set();
  }

  void ServiceOptions::checkUnused() const {
    for (const auto &option : std::initializer_list<std::shared_ptr<popl::Option>> {
           m_foreground, m_logFile, m_logLevel}) {
      if (option->is_set()) {
        throw SyntaxError ("--" + option->long_name() + " needs -S or -G");
      }
    }
  }

  ServiceSettings ServiceOptions::settings (const std::vector<std::string> &arguments,
      const MasterOptions &masterOptions) const {
    if (m_server->is_set() && m_router->is_set()) {
      throw SyntaxError ("-S and -G cannot be used together");
    }
    ServiceSettings s;
    s.isRouter = m_router->is_set();
    const auto &option = s.isRouter ? m_router : m_server;
    const std::string name = s.isRouter ? "-G" : "-S";

    for (const std::string &other : masterOptions.linkAndWork()) {
      const bool rts = other == "-R" || other == "-F";
      throw SyntaxError (other + " cannot be used with " + name + ": " +
                         (rts ? "give the keys \"rts\" and \"rts-gpio\" in the JSON file"
                          : "the settings are in the JSON file"));
    }
    if (option->count() > 1) {
      throw SyntaxError (name + " can only be given once");
    }
    if (arguments.size() > 1) {
      throw SyntaxError ("only one name can follow the JSON file: " + arguments[1]);
    }
    s.isForeground = m_foreground->is_set();
    s.file = option->value();
    if (!arguments.empty()) {
      s.key = arguments.front();
    }
    if (m_logFile->is_set()) {
      s.logFile = m_logFile->value (m_logFile->count() - 1);
    }
    s.logLevel = logLevel (masterOptions);
    return s;
  }

  LogLevel ServiceOptions::logLevel (const MasterOptions &masterOptions) const {
    const bool quiet = masterOptions.isQuiet(), verbose = masterOptions.isVerbose();

    if (quiet + verbose + m_logLevel->is_set() > 1) {
      throw SyntaxError ("-q, -v and --log-level cannot be used together");
    }
    if (quiet) {
      return LogLevel::Warning;
    }
    if (verbose) {
      return LogLevel::Debug;
    }
    if (!m_logLevel->is_set()) {
      return LogLevel::Info;
    }
    return static_cast<LogLevel> (parseChoice ("log level", m_logLevel->value (m_logLevel->count() - 1),
                                  {"error", "warning", "info", "debug"}));
  }
}
