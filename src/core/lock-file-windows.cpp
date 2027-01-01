// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/lock-file.h"

#include <stdexcept>
#include <system_error>
#include <windows.h>

namespace mbpoll {

  LockFile::LockFile (const std::string &path, Mode mode) : m_path (path) {
    // A file that is being removed gives "access denied" for a short time
    for (int attempt = 0; ; attempt++) {
      // Not shared: this is the lock. Windows also removes the file if the program is killed.
      const HANDLE file = ::CreateFileA (path.c_str(), GENERIC_READ | GENERIC_WRITE | DELETE, 0, nullptr,
                                         mode == Create ? OPEN_ALWAYS : OPEN_EXISTING,
                                         FILE_ATTRIBUTE_NORMAL | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
      const DWORD error = ::GetLastError();

      if (file != INVALID_HANDLE_VALUE) {
        m_handle = reinterpret_cast<intptr_t> (file);
        return;
      }
      if (error == ERROR_SHARING_VIOLATION) {
        m_isHeldByAnother = true;
        return;
      }
      if (mode == OnlyIfExists && (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)) {
        return;
      }
      if (error != ERROR_ACCESS_DENIED || attempt == 20) {
        throw std::runtime_error ("Cannot open " + path + ": " +
                                  std::system_category().message (static_cast<int> (error)));
      }
      ::Sleep (10);
    }
  }

  LockFile::~LockFile() {
    if (isTaken()) {
      ::CloseHandle (reinterpret_cast<HANDLE> (m_handle));
    }
  }
}
