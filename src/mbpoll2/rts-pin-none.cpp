// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Systems without GPIO lines
#include "mbpoll2/rts-pin.h"

#include <stdexcept>

namespace mbpoll {

  RtsPin::RtsPin (const GpioLine &, Rts) {
    throw std::runtime_error ("A GPIO line can be used for RTS only on Linux");
  }

  RtsPin::~RtsPin() = default;

  void RtsPin::set (bool) {}
}
