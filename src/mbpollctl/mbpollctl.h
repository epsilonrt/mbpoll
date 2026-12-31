// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/program.h"

namespace mbpoll {

  // The program mbpollctl: controls the servers and routers started by mbpoll2
  class Mbpollctl : public Program {
    public:
      Mbpollctl (std::ostream &out, std::ostream &err);

    protected:
      int execute (const std::vector<std::string> &arguments) override;
  };
}
