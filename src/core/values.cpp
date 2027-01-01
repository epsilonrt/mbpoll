// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/values.h"

#include <cstdio>
#include <ostream>

namespace mbpoll {

  namespace {

    void printReference (std::ostream &os, int reference, bool hex) {
      char text[30];

      std::snprintf (text, sizeof (text), hex ? "[0x%04X]: \t" : "[%d]: \t", reference);
      os << text;
    }
  }

  std::string tableName (Table table) {
    switch (table) {
      case Table::Coil:
        return "discrete output (coil)";
      case Table::DiscreteInput:
        return "discrete input";
      case Table::InputRegister:
        return "input register";
      case Table::HoldingRegister:
        return "output (holding) register";
    }
    return "unknown";
  }

  void printRegisters (std::ostream &os, const Values &values, int first, const uint16_t *registers,
                       bool hexReferences) {
    const int size = values.type.size();

    for (int i = 0; i < values.count * size; i += size) {
      printReference (os, first + i, hexReferences);
      os << values.type.toText (registers + i) << '\n';
    }
    os.flush();
  }

  void printBits (std::ostream &os, const Values &values, int first, const bool *bits,
                  bool hexReferences) {
    for (int i = 0; i < values.count; i++) {
      printReference (os, first + i, hexReferences);
      os << (bits[i] ? '1' : '0') << '\n';
    }
    os.flush();
  }
}
