// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/settings.h"

#include <string>

namespace mbpoll {

  // Direction of a RS-485 driver given by a GPIO line of the system, without root privileges.
  // The line has the levels of a RTS signal, which is active low:
  //   Rts::AfterSending  high when sending, low the rest of the time
  //   Rts::Sending       low when sending, high the rest of the time
  class RtsPin {
    public:
      // Takes the line and puts the driver in reception. Throws a std::runtime_error.
      RtsPin (const GpioLine &line, Rts rts);
      ~RtsPin();
      RtsPin (const RtsPin &) = delete;
      RtsPin &operator= (const RtsPin &) = delete;

      // State of RTS: on is the low level
      void set (bool on);

      // The line, with the names given by the system
      std::string description() const { return m_description; }

    private:
      int m_fd = -1;
      std::string m_description;
  };
}
