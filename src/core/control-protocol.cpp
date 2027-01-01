// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/control-protocol.h"

#include <stdexcept>

namespace mbpoll {

  std::string protocolName (Table table) {
    switch (table) {
      case Table::Coil:
        return "coil";
      case Table::DiscreteInput:
        return "discrete-input";
      case Table::InputRegister:
        return "input-register";
      case Table::HoldingRegister:
        return "holding-register";
    }
    return "";
  }

  Table tableFromName (const std::string &name) {
    for (const Table table : {Table::Coil, Table::DiscreteInput, Table::InputRegister, Table::HoldingRegister}) {
      if (name == protocolName (table)) {
        return table;
      }
    }
    throw std::runtime_error ("unknown table: " + name);
  }
}
