// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/files.h"

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

namespace mbpoll {

  void makePrivateDirectory (const std::string &path) {
    const size_t slash = path.find_last_of ('/');

    if (::mkdir (path.c_str(), 0700) == 0 || errno == EEXIST) {
      return;
    }
    if (errno == ENOENT && slash != std::string::npos && slash > 0) {
      makePrivateDirectory (path.substr (0, slash));
      if (::mkdir (path.c_str(), 0700) == 0 || errno == EEXIST) {
        return;
      }
    }
    throw std::runtime_error ("Cannot create the directory " + path + ": " + std::strerror (errno));
  }

  std::string absolutePath (const std::string &path) {
    char directory[4096];

    if (path.empty() || path[0] == '/' || !::getcwd (directory, sizeof (directory))) {
      return path;
    }
    return std::string (directory) + "/" + path;
  }

  int processId() {
    return static_cast<int> (::getpid());
  }

  std::string localTime (std::time_t time) {
    std::tm t {};
    char text[30];

    ::localtime_r (&time, &t);
    std::strftime (text, sizeof (text), "%Y-%m-%d %H:%M:%S", &t);
    return text;
  }
}
