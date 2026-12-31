// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/mbpoll2.h"

#include <iostream>

int main (int argc, char *argv[]) {
  return mbpoll::Mbpoll2 (std::cout, std::cerr).run (argc, argv);
}
