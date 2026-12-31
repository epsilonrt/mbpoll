// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/rts-pin.h"
#include "mbpoll2/settings.h"
#include "mbpoll2/text-output.h"

#include <functional>
#include <memory>
#include <modbuspp.h>
#include <vector>

namespace mbpoll {

  // Reads and writes the slaves as a master
  class Poller {
    public:
      // "stopped" becomes true when the user asks for the end
      Poller (const Settings &settings, TextOutput &output, std::function<bool()> stopped);

      // Opens the link and does the work. Returns false if at least one request failed. Throws
      // if the link cannot be opened.
      bool run();

    private:
      void configure();
      void configureRts();
      void open();
      void read();
      void readSlave (Modbus::Slave &slave);
      bool readBits (Modbus::Slave &slave, int address, int quantity);
      bool readRegisters (Modbus::Slave &slave, int address, int quantity);
      void write();
      void reportSlaveId();
      void fail (const std::string &what);
      void wait (int ms) const;

      const Settings &m_settings;
      TextOutput &m_output;
      const std::function<bool()> m_stopped;
      std::unique_ptr<RtsPin> m_rtsPin; // used by m_master, destroyed after it
      Modbus::Master m_master;
      Statistics m_statistics;
      // Values of a request
      bool m_bits[MODBUS_MAX_READ_BITS];
      uint16_t m_registers[MODBUS_MAX_READ_REGISTERS];
  };
}
