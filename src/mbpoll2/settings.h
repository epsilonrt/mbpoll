// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/values.h"

#include <optional>
#include <string>

namespace mbpoll {

  enum class Mode { Rtu, Tcp };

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
  struct Settings : Values {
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
    bool reportSlaveId = false;
    int pollRate = 1000;          // ms
    int polls = 0;                // 0: until Ctrl-C
    bool writeMultiple = false;   // function 16, even for a single register

    // Display
    bool hexReferences = false;
    bool quiet = false;
    bool verbose = false;
  };
}
