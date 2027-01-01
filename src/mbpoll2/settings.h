// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/data-type.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mbpoll {

  enum class Mode { Rtu, Tcp };

  // The four tables of a Modbus slave, with the numbers of the option -t
  enum class Table { Coil = 0, DiscreteInput = 1, InputRegister = 3, HoldingRegister = 4 };

  inline bool isBits (Table table) {
    return table == Table::Coil || table == Table::DiscreteInput;
  }

  // Direction of a RS-485 driver
  enum class Rts {
    None,
    AfterSending, // -R: RTS is on when the line is free
    Sending       // -F: RTS is on during the transmission
  };

  // A GPIO line, with the numbers of the Linux kernel: /dev/gpiochipN and the line of this chip
  struct GpioLine {
    int chip;
    int offset;
  };

  // What to do, once the command line is checked
  struct Settings {
    // Link
    Mode mode = Mode::Tcp;
    std::string device;           // port, or host
    std::string service = "502";  // TCP only
    int baudrate = 19200;         // the next ones: RTU only
    char parity = 'E';
    int stopbits = 1;
    Rts rts = Rts::None;
    std::optional<GpioLine> rtsGpio; // instead of the RTS signal of the port
    double timeout = 1.0;         // s
    bool maxSlaveQuirk = false;
    bool broadcastReplyQuirk = false;

    // Work
    std::vector<int> slaves {1};
    std::vector<int> references {1};
    int count = 1;                // number of values from each reference
    bool pduAddressing = false;   // the first reference is 0
    Table table = Table::HoldingRegister;
    DataType type;
    bool reportSlaveId = false;
    int pollRate = 1000;          // ms
    int polls = 0;                // 0: until Ctrl-C

    // Values to write: one of them is empty, both if nothing has to be written
    std::vector<uint16_t> registers;
    std::vector<bool> bits;
    bool writeMultiple = false;   // function 16, even for a single register

    // Display
    bool hexReferences = false;
    bool quiet = false;
    bool verbose = false;

    bool isWriting() const { return !registers.empty() || !bits.empty(); }

    // Number of registers, or of bits, of a value
    int valueSize() const { return isBits (table) ? 1 : type.size(); }
  };
}
