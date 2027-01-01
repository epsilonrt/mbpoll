// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/text-output.h"
#include "core/number.h"
#include "core/version.h"

#include <cstdio>
#include <ostream>

namespace mbpoll {

  namespace {

    template <class... Args>
    std::string print (const char *format, Args... args) {
      char buffer[100];
      std::snprintf (buffer, sizeof (buffer), format, args...);
      return buffer;
    }
  }

  std::string tableName (Table table) {
    switch (table) {
      case Table::Coil:
        return "discrete output (coil)";
      case Table::DiscreteInput:
        return "discrete input";
      case Table::InputRegister:
        return "input register";
      case Table::HoldingRegister:
        return "output (holding) register";
    }
    return "unknown";
  }

  TextOutput::TextOutput (const Settings &settings, std::ostream &out, std::ostream &err)
    : m_settings (settings), m_out (out), m_err (err) {}

  void TextOutput::hello() {
    m_err << "mbpoll2 " MBPOLL_VERSION " - Modbus master\n"
          "Copyright (c) 2015-2026 Pascal JEAN and the contributors of mbpoll\n"
          "This program comes with ABSOLUTELY NO WARRANTY.\n"
          "This is free software, and you are welcome to redistribute it\n"
          "under certain conditions; type 'mbpoll2 -w' for details.\n" << std::endl;
  }

  void TextOutput::link (const std::string &rtsGpio) {
    const std::string times = print ("t/o %.2f s, poll rate %d ms", m_settings.timeout,
                                     m_settings.pollRate);

    m_err << "Communication.........: " << m_settings.device;
    if (m_settings.mode == Mode::Rtu) {
      m_err << ", " << m_settings.baudrate << "-8" << m_settings.parity << m_settings.stopbits
            << "\n                        " << times;
      if (!rtsGpio.empty()) {
        m_err << "\nRTS...................: " << rtsGpio << ", "
              << (m_settings.rts == Rts::Sending ? "low" : "high") << " when sending";
      }
    }
    else {
      m_err << ", port " << m_settings.service << ", " << times;
    }
    m_err << std::endl;
  }

  void TextOutput::settings (const std::string &rtsGpio) {
    m_err << "Protocol configuration: Modbus " << (m_settings.mode == Mode::Rtu ? "RTU" : "TCP");
    if (m_settings.reportSlaveId) {
      m_err << "\nSlave configuration...: address = " << m_settings.slaves.front()
            << ", report slave id" << std::endl;
      link (rtsGpio);
      return;
    }
    m_err << "\nSlave configuration...: address = " << toText (m_settings.slaves)
          << "\n                        start reference = ";
    if (m_settings.references.size() > 1) {
      m_err << toText (m_settings.references) << std::endl;
    }
    else {
      m_err << m_settings.references.front() << ", count = " << m_settings.count << std::endl;
    }
    link (rtsGpio);
    m_err << "Data type.............: ";
    if (isBits (m_settings.table)) {
      m_err << tableName (m_settings.table);
    }
    else {
      m_err << m_settings.type.description() << ", " << tableName (m_settings.table) << " table";
    }
    m_err << "\n" << std::endl;
  }

  void TextOutput::polling (int slave) {
    // With several slaves, the values have no meaning without this line
    std::ostream &os = m_settings.slaves.size() > 1 ? m_out : m_err;

    os << "-- Polling slave " << slave << "..."
       << (m_settings.polls == 1 ? "" : " (Ctrl-C to stop)") << std::endl;
  }

  std::string TextOutput::reference (int reference) const {
    return m_settings.hexReferences ? print ("[0x%04X]: \t", static_cast<unsigned> (reference))
           : print ("[%d]: \t", reference);
  }

  void TextOutput::registers (int first, const uint16_t *values) {
    const int size = m_settings.type.size();

    for (int i = 0; i < m_settings.count * size; i += size) {
      m_out << reference (first + i) << m_settings.type.toText (values + i) << '\n';
    }
    m_out.flush();
  }

  void TextOutput::bits (int first, const bool *values) {
    for (int i = 0; i < m_settings.count; i++) {
      m_out << reference (first + i) << (values[i] ? '1' : '0') << '\n';
    }
    m_out.flush();
  }

  void TextOutput::written() {
    m_err << "Written " << m_settings.count << " references." << std::endl;
  }

  void TextOutput::slaveReport (const std::vector<uint8_t> &report) {
    if (report.size() < 2) {
      error ("no data available");
      return;
    }
    m_out << "Length: " << report.size() << "\nId    : " << print ("0x%02X", report[0])
          << "\nStatus: " << (report[1] ? "On" : "Off") << '\n';
    if (report.size() > 2) {
      m_out << "Data  : ";
      for (size_t i = 2; i < report.size(); i++) {
        const uint8_t c = report[i];

        // ASCII, whatever the language of the system is
        if (c >= 0x20 && c < 0x7F) {
          m_out << static_cast<char> (c);
        }
        else {
          m_out << print ("\\%02X", c);
        }
      }
      m_out << '\n';
    }
    m_out.flush();
  }

  void TextOutput::error (const std::string &text) {
    m_err << text << std::endl;
  }

  void TextOutput::message (const std::string &text) {
    m_err << text << std::endl;
  }

  void TextOutput::end (const Statistics &s, bool interrupted) {
    if (m_settings.polls != 1 && !m_settings.isWriting() && !m_settings.reportSlaveId) {
      m_err << "--- " << m_settings.device << " poll statistics ---\n"
            << print ("%d frames transmitted, %d received, %d errors, %.1f%% frame loss",
                      s.transmitted, s.received, s.errors,
                      s.transmitted ? (s.transmitted - s.received) * 100.0 / s.transmitted : 0.0)
            << std::endl;
    }
    if (interrupted) {
      m_err << "\neverything was closed.\nHave a nice day !" << std::endl;
    }
  }
}
