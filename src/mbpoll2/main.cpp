// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/mbpoll2.h"
#include "mbpoll2/stop-signal.h"

#include <iostream>

int main (int argc, char *argv[]) {
  mbpoll::catchInterrupt();
  return mbpoll::Mbpoll2 (std::cout, std::cerr, mbpoll::stopRequested).run (argc, argv);
}
