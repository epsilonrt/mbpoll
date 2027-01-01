// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/program.h"
#include "mbpoll2/master-options.h"
#include "mbpoll2/service-options.h"

#include <functional>

namespace mbpoll {

  // The program mbpoll2: Modbus master, server or router
  class Mbpoll2 : public Program {
    public:
      // "stopped" becomes true when the user asks for the end
      Mbpoll2 (std::ostream &out, std::ostream &err,
               std::function<bool()> stopped = [] { return false; });

    protected:
      void addOptions (popl::OptionParser &parser) override;
      int execute (const std::vector<std::string> &arguments) override;

    private:
      int poll (const std::vector<std::string> &arguments);
      int serve (const std::vector<std::string> &arguments);
      int serve (ServiceSettings settings, const std::function<void (int number)> &onReady);

      const std::function<bool()> m_stopped;
      MasterOptions m_masterOptions;
      ServiceOptions m_serviceOptions;
  };
}
