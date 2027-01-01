// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "check.h"

#include <atomic>
#include <modbuspp.h>
#include <mutex>
#include <thread>

// A Modbus slave for the tests: each table has 200 elements, whose values depend on the
// reference. The slaves 10, 11 and 12 have different values. Its thread and that of the test never
// use the data at the same time: Server::run() has no lock for that.
class Device {
  public:
    Device (Modbus::Net net, const std::string &connection, const std::string &settings)
      : server (net, connection, settings) {
      for (int slave = 10; slave <= 12; slave++) {
        add (slave);
      }
      CHECK (server.open());
      m_thread = std::thread ([this] {
        while (!m_stop) {
          if (m_isWanted) { // otherwise, this thread would almost always have the lock
            std::this_thread::yield();
            continue;
          }
          const std::lock_guard<std::mutex> lock (m_mutex);
          server.poll (20);
        }
      });
    }
    ~Device() {
      m_stop = true;
      m_thread.join();
    }

    uint16_t reg (int reference) {
      const Access access (*this);
      uint16_t value;
      CHECK (server.slave (10).readRegisters (reference, &value) == 1);
      return value;
    }

    bool coil (int reference) {
      const Access access (*this);
      bool value;
      CHECK (server.slave (10).readCoils (reference, &value) == 1);
      return value;
    }

  private:
    struct Access {
      explicit Access (Device &d) : device (d) {
        device.m_isWanted = true;
        device.m_mutex.lock();
      }
      ~Access() {
        device.m_isWanted = false;
        device.m_mutex.unlock();
      }
      Access (const Access &) = delete;
      Access &operator= (const Access &) = delete;
      Device &device;
    };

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
    std::mutex m_mutex;
    std::atomic<bool> m_stop {false}, m_isWanted {false};
    std::thread m_thread;
};
