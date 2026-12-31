// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/program.h"

namespace mbpoll {

  // The program mbpoll2: Modbus master, server or router
  class Mbpoll2 : public Program {
    public:
      Mbpoll2 (std::ostream &out, std::ostream &err);

    protected:
      int execute (const std::vector<std::string> &arguments) override;
  };
}
