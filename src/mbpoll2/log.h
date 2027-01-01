// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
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
      static constexpr size_t NoLimit = 0;

      // Without any path, writes on "err". Otherwise adds the messages at the end of this file.
      // Before this file becomes larger than "maxSize" bytes, its content goes to the file
      // Registry::oldLog (path), which is replaced. Throws a std::runtime_error if it cannot be
      // opened.
      Log (std::ostream &err, const std::string &path, LogLevel level, size_t maxSize = NoLimit);

      // Does nothing if the level of the log does not include this one
      void write (LogLevel level, const std::string &text);

      // Until the next call, the warnings are added to this list instead of the log
      void divertWarnings (std::vector<std::string> *list);

    private:
      void startAgain();

      std::mutex m_mutex;
      const std::string m_path;
      const size_t m_maxSize;
      size_t m_size = 0; // of the file, only known if it has a limit
      std::ofstream m_file;
      std::ostream &m_stream;
      const LogLevel m_level;
      std::vector<std::string> *m_warnings = nullptr;
  };
}
