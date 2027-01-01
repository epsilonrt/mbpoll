// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Takes the place of the RtsGpio of libmodbuspp, which drives the line: writes the levels in
// rtsLevels. No line of the computer is used.
#include "fake-rts-gpio.h"

#include <rtsgpio_p.h>

std::string rtsLevels;

namespace Modbus {

  RtsGpio::RtsGpio (int chip, int line, bool on)
    : fd (-1), text ("fake" + std::to_string (chip) + " line " + std::to_string (line)) {
    rtsLevels = on ? "L" : "H";
  }

  RtsGpio::~RtsGpio() {
    rtsLevels += '.';
  }

  void RtsGpio::set (bool on) {
    const char level = on ? 'L' : 'H';
    if (rtsLevels.back() != level) {
      rtsLevels += level;
    }
  }
}
