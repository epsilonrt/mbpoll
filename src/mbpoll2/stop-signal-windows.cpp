// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/stop-signal.h"

#include <csignal>
#include <windows.h>

namespace mbpoll {

  namespace {

    // The only global variable: a signal handler can do nothing else
    volatile std::sig_atomic_t requested = 0;

    extern "C" void onInterrupt (int) {
      requested = 1;
    }

    // Ctrl-Break, closed console, end of the session. Windows calls it in another thread and ends
    // the program as soon as it returns: waits for main(), whose end stops this thread. Windows
    // gives a few seconds.
    extern "C" void onBreak (int) {
      requested = 1;
      for (;;) {
        ::Sleep (1000);
      }
    }
  }

  void catchInterrupt() {
    std::signal (SIGINT, onInterrupt);
  }

  void catchTermination() {
    std::signal (SIGBREAK, onBreak);
  }

  bool stopRequested() {
    return requested != 0;
  }
}
