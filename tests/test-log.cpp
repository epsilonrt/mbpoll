// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "check.h"
#include "core/registry.h"
#include "mbpoll2/log.h"

#include <cstdio>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>

using namespace mbpoll;

static std::vector<std::string> lines (std::istream &is) {
  std::vector<std::string> list;
  for (std::string line; std::getline (is, line);) {
    list.push_back (line);
  }
  return list;
}

int main() {
  const std::string path = "test-log.txt";
  std::stringstream err;

  // Date, level, and only the levels asked for
  {
    Log log (err, "", LogLevel::Warning);
    log.write (LogLevel::Error, "one");
    log.write (LogLevel::Warning, "two");
    log.write (LogLevel::Info, "three");
    log.write (LogLevel::Debug, "four");
  }
  auto l = lines (err);
  const std::string date = "\\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d:\\d\\d\\.\\d{3} ";
  CHECK (l.size() == 2);
  CHECK (std::regex_match (l[0], std::regex (date + "error: one")));
  CHECK (std::regex_match (l[1], std::regex (date + "warning: two")));

  // The file is not erased. Several threads, each line stays whole.
  std::remove (path.c_str());
  std::ofstream (path) << "before\n";
  std::stringstream unused;
  {
    Log log (unused, path, LogLevel::Debug);
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; i++) {
      threads.emplace_back ([&log] {
        for (int n = 0; n < 100; n++) {
          log.write (LogLevel::Debug, "frame");
        }
      });
    }
    for (auto &t : threads) {
      t.join();
    }
  }
  CHECK (unused.str().empty());
  {
    std::ifstream file (path);
    l = lines (file);
  }
  CHECK (l.size() == 401 && l[0] == "before");
  for (size_t i = 1; i < l.size(); i++) {
    CHECK (std::regex_match (l[i], std::regex (date + "debug: frame")));
  }
  std::remove (path.c_str());

  // A limited size: the previous part is in the other file, and nothing is lost
  {
    Log log (unused, path, LogLevel::Info, 2000);
    for (int i = 0; i < 150; i++) {
      log.write (LogLevel::Info, "message " + std::to_string (i));
    }
  }
  {
    std::ifstream old (Registry::oldLog (path)), file (path);
    l = lines (old);
    const auto end = lines (file);
    CHECK (!l.empty() && !end.empty() && end.size() + l.size() < 150);
    l.insert (l.end(), end.begin(), end.end());
    for (size_t i = 0; i < l.size(); i++) {
      CHECK (l[i].substr (l[i].find ("message")) == "message " + std::to_string (150 - l.size() + i));
    }
  }
  const auto size = [] (const std::string &name) {
    return static_cast<int> (std::ifstream (name, std::ios::binary | std::ios::ate).tellg());
  };
  CHECK (size (path) <= 2000 && size (Registry::oldLog (path)) <= 2000);
  { // what is already in the file counts
    std::ofstream (path) << std::string (1990, 'x') << "\n";
    Log log (unused, path, LogLevel::Info, 2000);
    log.write (LogLevel::Info, "new");
  }
  CHECK (size (path) < 100 && size (Registry::oldLog (path)) >= 1991);
  std::remove (path.c_str());
  std::remove (Registry::oldLog (path).c_str());

  std::string error;
  try {
    Log (err, "no-such-directory/log", LogLevel::Info);
  }
  catch (const std::runtime_error &e) {
    error = e.what();
  }
  CHECK (error == "Cannot open the log file no-such-directory/log: No such file or directory");
  return 0;
}
