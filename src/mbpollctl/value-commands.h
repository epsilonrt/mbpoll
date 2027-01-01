// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/value-options.h"
#include "mbpollctl/command.h"

namespace mbpoll {

  class ReadCommand : public Command {
    public:
      ReadCommand (std::ostream &out, std::ostream &err);

    protected:
      void addOptions (popl::OptionParser &parser) override;
      int execute (int number, const std::vector<std::string> &arguments) override;

    private:
      ValueOptions m_options;
  };

  class WriteCommand : public Command {
    public:
      WriteCommand (std::ostream &out, std::ostream &err);

    protected:
      void addOptions (popl::OptionParser &parser) override;
      int execute (int number, const std::vector<std::string> &arguments) override;

    private:
      ValueOptions m_options;
  };
}
