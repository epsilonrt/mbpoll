// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpollctl/mbpollctl.h"

namespace mbpoll {

  Mbpollctl::Mbpollctl (std::ostream &out, std::ostream &err)
    : Program ("mbpollctl", "[options] command [arguments...]",
               "Controls the running servers and routers of mbpoll2. Under development, see\n"
               "https://github.com/epsilonrt/mbpoll/blob/v2/ROADMAP.md", out, err) {}

  int Mbpollctl::execute (const std::vector<std::string> &arguments) {
    if (arguments.empty()) {
      throw SyntaxError ("command missing");
    }
    throw SyntaxError ("unknown command: " + arguments.front());
  }
}
