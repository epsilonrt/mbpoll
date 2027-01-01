// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/lock-file.h"

#include <memory>
#include <string>
#include <vector>

namespace mbpoll {

  // The running servers and routers of this user. Each one has a number and, in a private
  // directory, the files N.lock, N.sock (to control it) and N.log.
  class Registry {
    public:
      static constexpr int MaxNumber = 255;

      // The variable MBPOLL_STATE_DIR replaces the directory of the user
      Registry();

      // A number, as long as this object exists
      class Number {
        public:
          int value() const { return m_value; }

        private:
          friend class Registry;
          Number (int value, std::unique_ptr<LockFile> lock) : m_value (value), m_lock (std::move (lock)) {}

          int m_value;
          std::unique_ptr<LockFile> m_lock;
      };

      // Takes the first free number, and removes what a killed program has left there.
      // Throws a std::runtime_error.
      Number take() const;

      // Also removes what a killed program has left, except its log. On Windows, its socket waits
      // until the number is used again.
      bool isRunning (int number) const;
      std::vector<int> running() const;

      const std::string &directory() const { return m_directory; }
      std::string socketPath (int number) const { return path (number, "sock"); }
      std::string logPath (int number) const { return path (number, "log"); }

      // Previous part of a log whose size is limited
      static std::string oldLog (const std::string &log) { return log + ".1"; }

    private:
      std::string path (int number, const std::string &extension) const;

      const std::string m_directory;
  };
}
