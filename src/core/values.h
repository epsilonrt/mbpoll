// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/data-type.h"

#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace mbpoll {

  // The four tables of a Modbus slave, with the numbers of the option -t
  enum class Table { Coil = 0, DiscreteInput = 1, InputRegister = 3, HoldingRegister = 4 };

  inline bool isBits (Table table) {
    return table == Table::Coil || table == Table::DiscreteInput;
  }

  // Name of a table in the messages, e.g. "output (holding) register"
  std::string tableName (Table table);

  // The values to read or to write, as the user asks for them
  struct Values {
    std::vector<int> slaves {1};
    std::vector<int> references {1};
    int count = 1;                // number of values from each reference
    bool pduAddressing = false;   // the first reference is 0
    Table table = Table::HoldingRegister;
    DataType type;

    // Values to write: one of them is empty, both if nothing has to be written
    std::vector<uint16_t> registers;
    std::vector<bool> bits;

    bool isWriting() const { return !registers.empty() || !bits.empty(); }

    // Number of registers, or of bits, of a value
    int valueSize() const { return isBits (table) ? 1 : type.size(); }
  };

  // Display "count" values, one per line with its reference. In a terminal, the messages of the
  // standard error are between them: nothing is left in the buffer of the stream.
  void printRegisters (std::ostream &os, const Values &values, int first, const uint16_t *registers,
                       bool hexReferences = false);
  void printBits (std::ostream &os, const Values &values, int first, const bool *bits,
                  bool hexReferences = false);
}
