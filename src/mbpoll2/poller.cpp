// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/poller.h"
#include "mbpoll2/batch.h"

#include <algorithm>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

namespace mbpoll {

  Poller::Poller (const Settings &settings, TextOutput &output, std::function<bool()> stopped)
    : m_settings (settings), m_output (output), m_stopped (std::move (stopped)),
      m_bits(), m_registers() {}

  bool Poller::run() {
    configure();
    open();
    if (!m_settings.quiet) {
      m_output.settings (m_rtsPin ? m_rtsPin->description() : "");
    }
    if (m_settings.reportSlaveId) {
      reportSlaveId();
    }
    else if (m_settings.isWriting()) {
      write();
    }
    else {
      read();
    }
    m_master.close();
    m_output.end (m_statistics, m_stopped());
    return m_statistics.errors == 0;
  }

  void Poller::configure() {
    if (m_settings.mode == Mode::Rtu) {
      m_master.setBackend (Modbus::Rtu, m_settings.device, std::to_string (m_settings.baudrate) +
                           m_settings.parity + std::to_string (m_settings.stopbits));
    }
    else {
      m_master.setBackend (Modbus::Tcp, m_settings.device, m_settings.service);
    }

    unsigned quirks = Modbus::QuirkNone;
    if (m_settings.maxSlaveQuirk) {
      quirks |= Modbus::QuirkMaxSlave;
    }
    if (m_settings.broadcastReplyQuirk) {
      quirks |= Modbus::QuirkReplyToBroadcast;
    }
    if (quirks) {
      m_master.enableQuirks (quirks);
    }
    for (const int number : m_settings.slaves) {
      if (!m_master.hasSlave (number)) {
        m_master.addSlave (number);
      }
    }
    m_master.setDebug (m_settings.verbose);
    // Also that of the connection in TCP
    m_master.setResponseTimeout (m_settings.timeout);

    if (m_settings.rts != Rts::None && m_settings.mode == Mode::Rtu) {
      configureRts();
    }
  }

  void Poller::configureRts() {
    if (m_settings.rtsPin) {
      m_rtsPin = std::make_unique<RtsPin> (*m_settings.rtsPin, m_settings.rts);
      if (!m_master.rtu().setCustomRts ([this] (bool on) { m_rtsPin->set (on); })) {
        throw std::runtime_error ("Cannot use a GPIO line for RTS: " + Modbus::Device::lastError());
      }
    }
    if (!m_master.rtu().setRts (m_settings.rts == Rts::Sending ? Modbus::RtsUp : Modbus::RtsDown)) {
      m_output.message ("Warning: RTS cannot be used on this system, -R and -F have no effect");
    }
  }

  void Poller::open() {
    if (!m_master.open()) {
      if (!m_settings.quiet) {
        // The settings, default values included, help to find the reason
        m_output.link (m_rtsPin ? m_rtsPin->description() : "");
      }
      throw std::runtime_error ("Connection failed: " + m_master.openError());
    }
  }

  void Poller::read() {
    for (int n = 0; !m_stopped() && (m_settings.polls == 0 || n < m_settings.polls); n++) {
      for (size_t i = 0; i < m_settings.slaves.size() && !m_stopped(); i++) {
        // As in mbpoll 1, there is a pause before each slave, but not after the last one
        if (n > 0 || (i > 0 && m_settings.polls != 1)) {
          wait (m_settings.pollRate);
          if (m_stopped()) {
            break;
          }
        }
        const int number = m_settings.slaves[i];
        m_output.polling (number);
        readSlave (m_master.slave (number));
      }
    }
  }

  void Poller::readSlave (Modbus::Slave &slave) {
    const bool areBits = isBits (m_settings.table);
    const int offset = m_settings.pduAddressing ? 0 : 1;
    const auto batches = makeBatches (m_settings.references, m_settings.count * m_settings.valueSize(),
                                      areBits ? MODBUS_MAX_READ_BITS : MODBUS_MAX_READ_REGISTERS);

    slave.setPduAddressing (true);
    for (const Batch &batch : batches) {
      if (m_stopped()) {
        return;
      }
      m_statistics.transmitted++;
      const int address = batch.reference - offset;
      if (!(areBits ? readBits (slave, address, batch.quantity)
            : readRegisters (slave, address, batch.quantity))) {
        fail ("Read " + tableName (m_settings.table) + " failed");
        continue;
      }
      m_statistics.received++;
      for (size_t i = batch.first; i < batch.last; i++) {
        const int reference = m_settings.references[i];
        const int position = reference - batch.reference;

        if (areBits) {
          m_output.bits (reference, m_bits + position);
        }
        else {
          m_output.registers (reference, m_registers + position);
        }
      }
    }
  }

  bool Poller::readBits (Modbus::Slave &slave, int address, int quantity) {
    return (m_settings.table == Table::Coil ? slave.readCoils (address, m_bits, quantity)
            : slave.readDiscreteInputs (address, m_bits, quantity)) == quantity;
  }

  bool Poller::readRegisters (Modbus::Slave &slave, int address, int quantity) {
    return (m_settings.table == Table::HoldingRegister
            ? slave.readRegisters (address, m_registers, quantity)
            : slave.readInputRegisters (address, m_registers, quantity)) == quantity;
  }

  void Poller::write() {
    Modbus::Slave &slave = m_master.slave (m_settings.slaves.front());
    const int address = m_settings.references.front() - (m_settings.pduAddressing ? 0 : 1);
    int quantity, rc;

    slave.setPduAddressing (true);
    if (m_settings.table == Table::Coil) {
      quantity = static_cast<int> (m_settings.bits.size());
      // std::vector<bool> has no array
      const std::unique_ptr<bool[]> bits (new bool[m_settings.bits.size()]);
      std::copy (m_settings.bits.begin(), m_settings.bits.end(), bits.get());
      rc = quantity == 1 ? slave.writeCoil (address, bits[0])
           : slave.writeCoils (address, bits.get(), quantity);
    }
    else {
      quantity = static_cast<int> (m_settings.registers.size());
      rc = quantity == 1 && !m_settings.writeMultiple
           ? slave.writeRegister (address, m_settings.registers.front())
           : slave.writeRegisters (address, m_settings.registers.data(), quantity);
    }
    if (rc == quantity) {
      m_output.written();
    }
    else {
      fail ("Write " + tableName (m_settings.table) + " failed");
    }
  }

  void Poller::reportSlaveId() {
    std::vector<uint8_t> report (MODBUS_MAX_PDU_LENGTH);
    const int length = m_master.slave (m_settings.slaves.front())
                       .reportSlaveId (static_cast<uint16_t> (report.size()), report.data());
    if (length < 0) {
      fail ("Report slave ID failed");
      return;
    }
    report.resize (std::min (static_cast<size_t> (length), report.size()));
    m_output.slaveReport (report);
  }

  void Poller::fail (const std::string &what) {
    const std::string reason = Modbus::Device::lastError();

    // Ctrl-C interrupts the request: it is not an error
    if (!m_stopped()) {
      m_statistics.errors++;
      m_output.error (what + ": " + reason);
    }
  }

  // In small steps, to stop soon after Ctrl-C
  void Poller::wait (int ms) const {
    using Clock = std::chrono::steady_clock;
    const auto end = Clock::now() + std::chrono::milliseconds (ms);

    while (!m_stopped()) {
      const auto left = std::chrono::duration_cast<std::chrono::milliseconds> (end - Clock::now());
      if (left.count() <= 0) {
        return;
      }
      std::this_thread::sleep_for (std::min (left, std::chrono::milliseconds (50)));
    }
  }
}
