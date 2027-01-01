// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <fstream>
#include <iosfwd>
#include <mutex>
#include <string>
#include <vector>

namespace mbpoll {

  enum class LogLevel { Error, Warning, Info, Debug };

  // Log of a server or of a router: one line per message, with its date and its level. It may be
  // used by several threads.
  class Log {
    public:
      // Without any path, writes on "err". Otherwise adds the messages at the end of this file.
      // Throws a std::runtime_error if it cannot be opened.
      Log (std::ostream &err, const std::string &path, LogLevel level);

      // Does nothing if the level of the log does not include this one
      void write (LogLevel level, const std::string &text);

      // Until the next call, the warnings are added to this list instead of the log
      void divertWarnings (std::vector<std::string> *list);

    private:
      std::mutex m_mutex;
      std::ofstream m_file;
      std::ostream &m_stream;
      const LogLevel m_level;
      std::vector<std::string> *m_warnings = nullptr;
  };
}
