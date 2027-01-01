// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/log.h"

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <ostream>
#include <stdexcept>

namespace mbpoll {

  namespace {

    // Local time, e.g. 2027-01-31 08:05:09.250
    std::string now() {
      const auto time = std::chrono::system_clock::now();
      const std::time_t seconds = std::chrono::system_clock::to_time_t (time);
      const auto ms = std::chrono::duration_cast<std::chrono::milliseconds> (time.time_since_epoch());
      char date[30], text[40];

      std::strftime (date, sizeof (date), "%Y-%m-%d %H:%M:%S", std::localtime (&seconds));
      std::snprintf (text, sizeof (text), "%s.%03d", date, static_cast<int> (ms.count() % 1000));
      return text;
    }
  }

  Log::Log (std::ostream &err, const std::string &path, LogLevel level)
    : m_stream (path.empty() ? err : m_file), m_level (level) {
    if (!path.empty()) {
      errno = 0;
      m_file.open (path, std::ios::app);
      if (!m_file) {
        throw std::runtime_error ("Cannot open the log file " + path + ": " + std::strerror (errno));
      }
    }
  }

  void Log::write (LogLevel level, const std::string &text) {
    static const char *const names[] = {"error", "warning", "info", "debug"};

    if (level <= m_level) {
      const std::lock_guard<std::mutex> lock (m_mutex);
      m_stream << now() << " " << names[static_cast<int> (level)] << ": " << text << std::endl;
      m_stream.clear(); // after a full disk, the next messages are written
    }
  }
}
