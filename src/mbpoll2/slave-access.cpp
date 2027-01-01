// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/slave-access.h"

#include <algorithm>
#include <cerrno>
#include <memory>
#include <stdexcept>
#include <string>

namespace mbpoll {

  namespace {

    Modbus::BufferedSlave &findSlave (Modbus::Server &server, int slave) {
      if (!server.hasSlave (slave)) {
        throw std::runtime_error ("there is no slave " + std::to_string (slave));
      }
      return server.slave (slave);
    }

    std::unique_ptr<bool[]> toBits (const std::vector<uint16_t> &values) {
      std::unique_ptr<bool[]> bits (new bool[values.size()]);
      std::transform (values.begin(), values.end(), bits.get(), [] (uint16_t v) { return v != 0; });
      return bits;
    }

    // With "recovery-link", a request of a master tries until the link is back: the clients and
    // mbpollctl would wait too
    class RecoveryPause {
      public:
        explicit RecoveryPause (Modbus::Device &device)
          : m_device (device), m_isActive (device.recoveryLink()) {
          if (m_isActive) {
            m_device.setRecoveryLink (false);
          }
        }
        ~RecoveryPause() {
          if (m_isActive) {
            m_device.setRecoveryLink (true);
          }
        }
        RecoveryPause (const RecoveryPause &) = delete;
        RecoveryPause &operator= (const RecoveryPause &) = delete;

      private:
        Modbus::Device &m_device;
        const bool m_isActive;
    };
  }

  SlaveAccess::SlaveAccess (Modbus::Server &server, int slave)
    : m_server (server), m_slave (findSlave (server, slave)) {}

  void SlaveAccess::checkRange (Table table, int address, size_t count, bool isWriting) const {
    const size_t max = isBits (table) ? (isWriting ? MODBUS_MAX_WRITE_BITS : MODBUS_MAX_READ_BITS)
                       : isWriting ? MODBUS_MAX_WRITE_REGISTERS : MODBUS_MAX_READ_REGISTERS;

    if (address < 0 || count < 1 || count > max || static_cast<size_t> (address) + count > 65536) {
      throw std::runtime_error ("address or number of values out of range, " + std::to_string (max) +
                                " values at most");
    }
  }

  std::vector<uint16_t> SlaveAccess::read (Table table, int address, int count) {
    checkRange (table, address, count < 0 ? 0 : static_cast<size_t> (count), false);
    std::vector<uint16_t> values (static_cast<size_t> (count));
    const int reference = m_slave.dataAddress (address);

    check (isRemote() ? request ([&] { return transferRemote (table, reference, values); })
           : transfer (table, reference, values), values.size());
    return values;
  }

  void SlaveAccess::write (Table table, int address, const std::vector<uint16_t> &values) {
    checkRange (table, address, values.size(), true);
    const int reference = m_slave.dataAddress (address);

    if (isRemote()) {
      if (table == Table::DiscreteInput || table == Table::InputRegister) {
        throw std::runtime_error ("only the slave itself can write its " + tableName (table) + "s");
      }
      check (request ([&] { return storeRemote (table, reference, values); }), values.size());
      return;
    }
    // All or nothing: the blocks may end before the last value
    read (table, address, static_cast<int> (values.size()));
    check (store (table, reference, values), values.size());
  }

  int SlaveAccess::transfer (Table table, int reference, std::vector<uint16_t> &values) {
    const int count = static_cast<int> (values.size());

    if (isBits (table)) {
      const auto bits = toBits (values);
      const int rc = table == Table::Coil ? m_slave.readCoils (reference, bits.get(), count)
                     : m_slave.readDiscreteInputs (reference, bits.get(), count);
      std::copy_n (bits.get(), values.size(), values.begin());
      return rc;
    }
    return table == Table::InputRegister ? m_slave.readInputRegisters (reference, values.data(), count)
           : m_slave.readRegisters (reference, values.data(), count);
  }

  // Without the blocks, which are optional for the slaves of a router
  int SlaveAccess::transferRemote (Table table, int reference, std::vector<uint16_t> &values) {
    Modbus::Slave slave (m_slave.number(), m_slave.device());
    const int count = static_cast<int> (values.size());

    slave.setPduAddressing (m_slave.pduAddressing());
    if (isBits (table)) {
      const auto bits = toBits (values);
      const int rc = table == Table::Coil ? slave.readCoils (reference, bits.get(), count)
                     : slave.readDiscreteInputs (reference, bits.get(), count);
      std::copy_n (bits.get(), values.size(), values.begin());
      return rc;
    }
    return table == Table::InputRegister ? slave.readInputRegisters (reference, values.data(), count)
           : slave.readRegisters (reference, values.data(), count);
  }

  int SlaveAccess::store (Table table, int reference, const std::vector<uint16_t> &values) {
    const int count = static_cast<int> (values.size());

    switch (table) {
      case Table::Coil:
        return m_slave.writeCoils (reference, toBits (values).get(), count);
      case Table::DiscreteInput:
        return m_slave.writeDiscreteInputs (reference, toBits (values).get(), count);
      case Table::InputRegister:
        return m_slave.writeInputRegisters (reference, values.data(), count);
      case Table::HoldingRegister:
        return m_slave.writeRegisters (reference, values.data(), count);
    }
    return -1;
  }

  // A single value with the functions 5 and 6, as mbpoll2: some slaves only have them
  int SlaveAccess::storeRemote (Table table, int reference, const std::vector<uint16_t> &values) {
    Modbus::Slave slave (m_slave.number(), m_slave.device());
    const int count = static_cast<int> (values.size());

    slave.setPduAddressing (m_slave.pduAddressing());
    if (table == Table::Coil) {
      return count == 1 ? slave.writeCoil (reference, values[0] != 0)
             : slave.writeCoils (reference, toBits (values).get(), count);
    }
    return count == 1 ? slave.writeRegister (reference, values[0])
           : slave.writeRegisters (reference, values.data(), count);
  }

  // The link may be lost: opens it again for this request or for the next one, as the router does
  // for its clients
  int SlaveAccess::request (const std::function<int()> &exchange) {
    Modbus::Device &device = *m_slave.device();
    const bool recovery = device.recoveryLink() || m_server.recoveryLink();
    const RecoveryPause pause (device);

    if (!device.isOpen() && ! (recovery && device.open())) {
      throw std::runtime_error ("the link of the slave " + std::to_string (m_slave.number()) +
                                " is lost: " + device.openError());
    }
    device.flush(); // a response that came too late
    errno = 0;
    const int rc = exchange();
    const int error = errno;
    if (rc < 0 && error != ETIMEDOUT && error < MODBUS_ENOBASE && recovery) {
      device.close();
      device.open();
    }
    errno = error;
    return rc;
  }

  void SlaveAccess::check (int result, size_t count) const {
    if (result == static_cast<int> (count)) {
      return;
    }
    if (isRemote()) {
      throw std::runtime_error ("slave " + std::to_string (m_slave.number()) + ": " +
                                Modbus::Device::lastError());
    }
    throw std::runtime_error ("the blocks of the slave " + std::to_string (m_slave.number()) +
                              " do not contain all these values");
  }
}
