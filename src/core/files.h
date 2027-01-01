// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <ctime>
#include <string>

namespace mbpoll {

  // What the standard library does not do in the same way on all the systems

  // Directory of the running servers and routers of this user
  std::string defaultStateDirectory();

  // Creates this directory and those above, if they are missing. Only this user can use it.
  // Throws a std::runtime_error.
  void makePrivateDirectory (const std::string &path);

  // The same file, whatever the current directory becomes
  std::string absolutePath (const std::string &path);

  int processId();

  // e.g. 2027-01-31 08:05:09, in the time zone of the computer
  std::string localTime (std::time_t time);

  // A variable of the environment, or "other" if it is missing or empty
  std::string environment (const char *name, const std::string &other = "");
}
