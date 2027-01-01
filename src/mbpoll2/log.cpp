// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/log.h"
#include "core/files.h"
#include "core/registry.h"

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ostream>
#include <stdexcept>

namespace mbpoll {

  namespace {

    // Local time, e.g. 2027-01-31 08:05:09.250
    std::string now() {
      const auto time = std::chrono::system_clock::now();
      const auto ms = std::chrono::duration_cast<std::chrono::milliseconds> (time.time_since_epoch());
      char text[10];

      std::snprintf (text, sizeof (text), ".%03d", static_cast<int> (ms.count() % 1000));
      return localTime (std::chrono::system_clock::to_time_t (time)) + text;
    }
  }

  Log::Log (std::ostream &err, const std::string &path, LogLevel level, size_t maxSize)
    : m_path (path), m_maxSize (maxSize), m_stream (path.empty() ? err : m_file), m_level (level) {
    if (!path.empty()) {
      errno = 0;
      m_file.open (path, std::ios::app);
      if (!m_file) {
        throw std::runtime_error ("Cannot open the log file " + path + ": " + std::strerror (errno));
      }
      if (m_maxSize != NoLimit) {
        m_size = static_cast<size_t> (std::ifstream (path, std::ios::binary | std::ios::ate).tellg());
      }
    }
  }

  // Copied and not renamed: Windows refuses to rename a file that mbpollctl is reading
  void Log::startAgain() {
    m_file.close();
    {
      const std::ifstream previous (m_path, std::ios::binary);
      std::ofstream (Registry::oldLog (m_path), std::ios::binary) << previous.rdbuf();
    }
    m_file.open (m_path, std::ios::trunc);
    m_size = 0;
  }

  void Log::write (LogLevel level, const std::string &text) {
    static const char *const names[] = {"error", "warning", "info", "debug"};

    const std::lock_guard<std::mutex> lock (m_mutex);
    if (level == LogLevel::Warning && m_warnings) {
      m_warnings->push_back (text);
    }
    else if (level <= m_level) {
      const std::string line = now() + " " + names[static_cast<int> (level)] + ": " + text;

      if (m_maxSize != NoLimit && m_size > 0 && m_size + line.size() + 2 > m_maxSize) {
        startAgain();
      }
      m_size += line.size() + 2; // the end of a line has two characters on Windows
      m_stream << line << std::endl;
      m_stream.clear(); // after a full disk, the next messages are written
    }
  }

  void Log::divertWarnings (std::vector<std::string> *list) {
    const std::lock_guard<std::mutex> lock (m_mutex);
    m_warnings = list;
  }
}
