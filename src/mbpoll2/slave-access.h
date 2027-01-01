// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/values.h"

#include <cstdint>
#include <functional>
#include <modbuspp.h>
#include <vector>

namespace mbpoll {

  // Reads and writes a slave of a running server, or a real slave behind a router, between two
  // requests of the clients. The addresses are those of the Modbus protocol: the first one is 0.
  // A bit is a value 0 or 1. Everything throws a std::runtime_error.
  class SlaveAccess {
    public:
      SlaveAccess (Modbus::Server &server, int slave);

      std::vector<uint16_t> read (Table table, int address, int count);

      // A server also accepts the tables that a master cannot write
      void write (Table table, int address, const std::vector<uint16_t> &values);

    private:
      bool isRemote() const { return m_slave.device() != nullptr; }
      void checkRange (Table table, int address, size_t count, bool isWriting) const;
      int transfer (Table table, int reference, std::vector<uint16_t> &values);
      int transferRemote (Table table, int reference, std::vector<uint16_t> &values);
      int store (Table table, int reference, const std::vector<uint16_t> &values);
      int storeRemote (Table table, int reference, const std::vector<uint16_t> &values);
      int request (const std::function<int()> &exchange);
      void check (int result, size_t count) const;

      Modbus::Server &m_server;
      Modbus::BufferedSlave &m_slave;
  };
}
