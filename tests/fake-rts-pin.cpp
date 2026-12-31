// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Takes the place of the RtsPin of the system: writes the levels in rtsLevels
#include "fake-rts-pin.h"
#include "mbpoll2/rts-pin.h"

std::string rtsLevels;

namespace mbpoll {

  RtsPin::RtsPin (const GpioLine &line, Rts rts)
    : m_description ("fake" + std::to_string (line.chip) + " line " + std::to_string (line.offset)) {
    rtsLevels = rts == Rts::Sending ? "H" : "L";
  }

  RtsPin::~RtsPin() {
    rtsLevels += '.';
  }

  void RtsPin::set (bool on) {
    const char level = on ? 'L' : 'H';
    if (rtsLevels.back() != level) {
      rtsLevels += level;
    }
  }
}
