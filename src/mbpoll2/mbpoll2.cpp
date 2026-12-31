// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/mbpoll2.h"

namespace mbpoll {

  Mbpoll2::Mbpoll2 (std::ostream &out, std::ostream &err)
    : Program ("mbpoll2", "[options] device|host [values...]",
               "Modbus master, server and router. Under development, see\n"
               "https://github.com/epsilonrt/mbpoll/blob/v2/ROADMAP.md", out, err) {}

  int Mbpoll2::execute (const std::vector<std::string> &arguments) {
    if (arguments.empty()) {
      throw SyntaxError ("device or host parameter missing");
    }
    throw std::runtime_error ("this development version cannot read or write yet, use mbpoll");
  }
}
