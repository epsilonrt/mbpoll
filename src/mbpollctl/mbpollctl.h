// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/program.h"

namespace mbpoll {

  // The program mbpollctl: controls the servers and routers started by mbpoll2. Each command is a
  // program by itself.
  class Mbpollctl : public Program {
    public:
      Mbpollctl (std::ostream &out, std::ostream &err);

      int run (int argc, const char *const argv[]) override;

    protected:
      int execute (const std::vector<std::string> &arguments) override;
  };
}
