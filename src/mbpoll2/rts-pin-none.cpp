// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Systems without GPIO lines, or whose headers are older than Linux 5.10
#include "mbpoll2/rts-pin.h"

#include <stdexcept>

namespace mbpoll {

  RtsPin::RtsPin (const GpioLine &, Rts) {
    throw std::runtime_error ("This program cannot use a GPIO line for RTS: it must be built for Linux 5.10 or "
                              "later");
  }

  RtsPin::~RtsPin() = default;

  void RtsPin::set (bool) {}
}
