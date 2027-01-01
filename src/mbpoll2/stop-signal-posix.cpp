// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/stop-signal.h"

#include <csignal>

namespace mbpoll {

  namespace {

    // The only global variable: a signal handler can do nothing else
    volatile std::sig_atomic_t requested = 0;

    extern "C" void onStop (int) {
      requested = 1;
    }
  }

  void catchInterrupt() {
    std::signal (SIGINT, onStop);
  }

  void catchTermination() {
    std::signal (SIGTERM, onStop);
    if (std::signal (SIGHUP, onStop) == SIG_IGN) {
      std::signal (SIGHUP, SIG_IGN); // started by nohup
    }
  }

  bool stopRequested() {
    return requested != 0;
  }
}
