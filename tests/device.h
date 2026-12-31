// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "check.h"

#include <modbuspp.h>

// A Modbus slave for the tests: each table has 200 elements, whose values depend on the
// reference. The slaves 10, 11 and 12 have different values.
class Device {
  public:
    Device (Modbus::Net net, const std::string &connection, const std::string &settings)
      : server (net, connection, settings) {
      for (int slave = 10; slave <= 12; slave++) {
        add (slave);
      }
      CHECK (server.open() && server.run());
    }

    uint16_t reg (int reference) {
      uint16_t value;
      CHECK (server.slave (10).readRegisters (reference, &value) == 1);
      return value;
    }

    bool coil (int reference) {
      bool value;
      CHECK (server.slave (10).readCoils (reference, &value) == 1);
      return value;
    }

  private:
    void add (int slave) {
      Modbus::BufferedSlave &s = server.addSlave (slave);

      for (const auto table : {Modbus::Coil, Modbus::DiscreteInput, Modbus::InputRegister,
                               Modbus::HoldingRegister}) {
        CHECK (s.setBlock (table, 200) == 200);
      }
      for (int i = 1; i <= 200; i++) {
        CHECK (s.writeCoil (i, i % 3 == 0) == 1);
        CHECK (s.writeDiscreteInput (i, i % 2 == 0) == 1);
        CHECK (s.writeInputRegister (i, static_cast<uint16_t> (i * 7919)) == 1);
        CHECK (s.writeRegister (i, static_cast<uint16_t> (i * 1000 + slave)) == 1);
      }
    }

    Modbus::Server server;
};
