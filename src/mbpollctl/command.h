// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/program.h"
#include "core/registry.h"

#include <nlohmann/json.hpp>

namespace mbpoll {

  // A command of mbpollctl for a server or a router, whose number is the first argument. It is a
  // program by itself, with its options and its help: mbpollctl read -h
  class Command : public Program {
    public:
      // "parameters" follows the number in the help
      Command (const std::string &name, const std::string &parameters, const std::string &description,
               std::ostream &out, std::ostream &err);

    protected:
      int execute (const std::vector<std::string> &arguments) final;

      // With the arguments that follow the number
      virtual int execute (int number, const std::vector<std::string> &arguments) = 0;

      const Registry &registry() const { return m_registry; }
      void printWarnings (const nlohmann::json &reply) const;

    private:
      const Registry m_registry;
  };

  // Throws a SyntaxError if there is one
  void refuseArguments (const std::vector<std::string> &arguments);
}
