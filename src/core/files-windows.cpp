// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/files.h"

#include <cstdlib>
#include <stdexcept>
#include <system_error>
#include <windows.h>

namespace mbpoll {

  std::string defaultStateDirectory() {
    return environment ("LOCALAPPDATA", ".") + "\\mbpoll";
  }

  // Its rights are those of the directory above: %LOCALAPPDATA% is private
  void makePrivateDirectory (const std::string &path) {
    const size_t slash = path.find_last_of ("/\\");
    const auto create = [&path] {
      return ::CreateDirectoryA (path.c_str(), nullptr) != 0 || ::GetLastError() == ERROR_ALREADY_EXISTS;
    };

    if (create()) {
      return;
    }
    if (::GetLastError() == ERROR_PATH_NOT_FOUND && slash != std::string::npos && slash > 0) {
      makePrivateDirectory (path.substr (0, slash));
      if (create()) {
        return;
      }
    }
    const int error = static_cast<int> (::GetLastError());
    throw std::runtime_error ("Cannot create the directory " + path + ": " +
                              std::system_category().message (error));
  }

  std::string absolutePath (const std::string &path) {
    char full[MAX_PATH];

    return !path.empty() && ::_fullpath (full, path.c_str(), sizeof (full)) ? full : path;
  }

  int processId() {
    return static_cast<int> (::GetCurrentProcessId());
  }

  std::string localTime (std::time_t time) {
    std::tm t {};
    char text[30];

    ::localtime_s (&t, &time);
    std::strftime (text, sizeof (text), "%Y-%m-%d %H:%M:%S", &t);
    return text;
  }
}
