// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Numbers of the running servers. MBPOLL_STATE_DIR is set by ctest.
#include "check.h"
#include "core/registry.h"

#include <cstdio>
#include <fstream>
#include <set>
#include <thread>

using namespace mbpoll;

namespace {

  bool exists (const std::string &path) {
    return std::ifstream (path).is_open();
  }

  void numbers() {
    const Registry registry;
    CHECK (registry.running().empty() && !registry.isRunning (1));
    {
      const Registry::Number a = registry.take(), b = registry.take();
      CHECK (a.value() == 1 && b.value() == 2);
      CHECK (registry.running() == std::vector<int> ({1, 2}));
      CHECK (registry.isRunning (1) && !registry.isRunning (3));
    }
    CHECK (registry.running().empty());
    const Registry::Number c = registry.take();
    CHECK (c.value() == 1); // free again
  }

  // What a killed program leaves: its log can still be read, until its number is used again
  void leftovers() {
    const Registry registry;
    std::ofstream (registry.socketPath (1)) << "";
    std::ofstream (registry.directory() + "/1.lock") << "";
    std::ofstream (registry.logPath (1)) << "last words";
    CHECK (!registry.isRunning (1));
    CHECK (!exists (registry.socketPath (1)) && !exists (registry.directory() + "/1.lock"));
    CHECK (exists (registry.logPath (1)));
    const Registry::Number a = registry.take();
    CHECK (a.value() == 1 && !exists (registry.logPath (1)));
  }

  // Started at the same time, and stopped while others start
  void together() {
    for (int round = 0; round < 20; round++) {
      std::vector<std::thread> threads;
      std::vector<std::unique_ptr<Registry::Number>> taken (8);
      for (auto &number : taken) {
        threads.emplace_back ([&number] {
          const Registry registry;
          for (int i = 0; i < 10; i++) {
            number.reset();
            number = std::make_unique<Registry::Number> (registry.take());
            CHECK (registry.isRunning (number->value()));
          }
        });
      }
      for (std::thread &thread : threads) {
        thread.join();
      }
      std::set<int> numbers;
      for (const auto &number : taken) {
        numbers.insert (number->value());
      }
      CHECK (numbers.size() == taken.size());
      CHECK (Registry().running().size() == taken.size());
    }
  }
}

int main() {
  numbers();
  leftovers();
  together();
  return 0;
}
