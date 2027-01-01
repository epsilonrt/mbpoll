// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/mbpoll2.h"

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Runs mbpoll2 in the test, without starting a program
struct Result {
  int code;
  std::string out;
  std::string err;
};

inline Result run (const std::vector<std::string> &arguments,
                   std::function<bool()> stopped = [] { return false; }) {
  std::ostringstream out, err;
  std::vector<const char *> argv {"mbpoll2"};
  for (const std::string &a : arguments) {
    argv.push_back (a.c_str());
  }
  const int code = mbpoll::Mbpoll2 (out, err, stopped).run (static_cast<int> (argv.size()), argv.data());
  return {code, out.str(), err.str()};
}

inline bool contains (const std::string &text, const std::string &part) {
  if (text.find (part) == std::string::npos) {
    std::cerr << "\"" << part << "\" is not in:\n" << text << std::endl;
    return false;
  }
  return true;
}
