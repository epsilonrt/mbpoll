// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpollctl/command.h"

#include <memory>

namespace mbpoll {

  // The commands that concern a whole server or router

  // All of them: it has no number
  class ListCommand : public Program {
    public:
      ListCommand (std::ostream &out, std::ostream &err);

    protected:
      int execute (const std::vector<std::string> &arguments) override;
  };

  class StatusCommand : public Command {
    public:
      StatusCommand (std::ostream &out, std::ostream &err);

    protected:
      int execute (int number, const std::vector<std::string> &arguments) override;
  };

  class ConfigCommand : public Command {
    public:
      ConfigCommand (std::ostream &out, std::ostream &err);

    protected:
      void addOptions (popl::OptionParser &parser) override;
      int execute (int number, const std::vector<std::string> &arguments) override;

    private:
      std::shared_ptr<popl::Value<std::string>> m_load, m_set;
      std::shared_ptr<popl::Switch> m_save;
  };

  class RestartCommand : public Command {
    public:
      RestartCommand (std::ostream &out, std::ostream &err);

    protected:
      int execute (int number, const std::vector<std::string> &arguments) override;
  };

  class StopCommand : public Command {
    public:
      StopCommand (std::ostream &out, std::ostream &err);

    protected:
      int execute (int number, const std::vector<std::string> &arguments) override;
  };

  class LogCommand : public Command {
    public:
      LogCommand (std::ostream &out, std::ostream &err);

    protected:
      void addOptions (popl::OptionParser &parser) override;
      int execute (int number, const std::vector<std::string> &arguments) override;

    private:
      std::shared_ptr<popl::Switch> m_follow;
  };
}
