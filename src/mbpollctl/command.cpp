// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpollctl/command.h"
#include "core/number.h"

#include <ostream>

namespace mbpoll {

  Command::Command (const std::string &name, const std::string &parameters, const std::string &description,
                    std::ostream &out, std::ostream &err)
    : Program ("mbpollctl " + name, "number" + (parameters.empty() ? "" : " " + parameters), description +
               "\n\n  number     that of a server or of a router, see mbpollctl list", out, err) {}

  int Command::execute (const std::vector<std::string> &arguments) {
    if (arguments.empty()) {
      throw SyntaxError ("the number of a server or of a router is missing");
    }
    return execute (static_cast<int> (parseInteger ("number", arguments[0], 1, Registry::MaxNumber, 10)),
                    {arguments.begin() + 1, arguments.end()});
  }

  void Command::printWarnings (const nlohmann::json &reply) const {
    for (const std::string text : reply.value ("warnings", nlohmann::json::array())) {
      err() << "warning: " << text << std::endl;
    }
  }

  void refuseArguments (const std::vector<std::string> &arguments) {
    if (!arguments.empty()) {
      throw SyntaxError ("unexpected argument: " + arguments.front());
    }
  }
}
