// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>

namespace mbpoll {

  // A file that a single program can have. The system releases it at the end of the program, even
  // if it is killed: no process number has to be checked.
  class LockFile {
    public:
      enum Mode { Create, OnlyIfExists };

      // Does not wait. Throws a std::runtime_error if the file cannot be created.
      LockFile (const std::string &path, Mode mode);
      // Removes the file, if it was taken
      ~LockFile();
      LockFile (const LockFile &) = delete;
      LockFile &operator= (const LockFile &) = delete;

      bool isTaken() const { return m_handle != None; }
      bool isHeldByAnother() const { return m_isHeldByAnother; }

    private:
      static constexpr intptr_t None = -1;

      const std::string m_path;
      intptr_t m_handle = None;
      bool m_isHeldByAnother = false;
  };
}
