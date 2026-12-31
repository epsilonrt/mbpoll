// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/mbpoll2.h"

#include <csignal>
#include <iostream>

namespace {

  // The only global variable: a signal handler can do nothing else
  volatile std::sig_atomic_t interrupted = 0;

  extern "C" void onInterrupt (int) {
    interrupted = 1;
  }
}

int main (int argc, char *argv[]) {
  std::signal (SIGINT, onInterrupt);
  return mbpoll::Mbpoll2 (std::cout, std::cerr, [] { return interrupted != 0; }).run (argc, argv);
}
