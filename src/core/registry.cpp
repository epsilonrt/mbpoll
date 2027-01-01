// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/registry.h"
#include "core/files.h"

#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace mbpoll {

  std::string environment (const char *name, const std::string &other) {
    const char *value = std::getenv (name);

    return value && *value ? value : other;
  }

  Registry::Registry()
    : m_directory (environment ("MBPOLL_STATE_DIR", defaultStateDirectory())) {}

  std::string Registry::path (int number, const std::string &extension) const {
    return m_directory + "/" + std::to_string (number) + "." + extension;
  }

  Registry::Number Registry::take() const {
    makePrivateDirectory (m_directory);
    for (int n = 1; n <= MaxNumber; n++) {
      auto lock = std::make_unique<LockFile> (path (n, "lock"), LockFile::Create);

      if (lock->isTaken()) {
        std::remove (socketPath (n).c_str());
        std::remove (logPath (n).c_str());
        std::remove (oldLog (logPath (n)).c_str());
        return Number (n, std::move (lock));
      }
    }
    throw std::runtime_error ("No free number in " + m_directory);
  }

  bool Registry::isRunning (int number) const {
    const LockFile lock (path (number, "lock"), LockFile::OnlyIfExists);

    if (lock.isTaken()) { // by this object: the program is dead
      std::remove (socketPath (number).c_str());
    }
    return lock.isHeldByAnother();
  }

  std::vector<int> Registry::running() const {
    std::vector<int> numbers;

    for (int n = 1; n <= MaxNumber; n++) {
      if (isRunning (n)) {
        numbers.push_back (n);
      }
    }
    return numbers;
  }
}
