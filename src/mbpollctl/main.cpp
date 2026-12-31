// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpollctl/mbpollctl.h"

#include <iostream>

int main (int argc, char *argv[]) {
  return mbpoll::Mbpollctl (std::cout, std::cerr).run (argc, argv);
}
