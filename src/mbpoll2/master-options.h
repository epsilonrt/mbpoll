// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/settings.h"

#include <memory>
#include <popl.hpp>
#include <string>
#include <vector>

namespace mbpoll {

  // The options of mbpoll2 as a master: those of mbpoll 1, and the new ones
  class MasterOptions {
    public:
      void addTo (popl::OptionParser &parser);

      // Checks the options, once they are parsed, and the other arguments: device or host, then
      // the values to write. Throws a SyntaxError.
      Settings settings (const std::vector<std::string> &arguments) const;

      // Shared with the servers and the routers
      bool isQuiet() const { return m_quiet->is_set(); }
      bool isVerbose() const { return m_verbose->is_set(); }

      // The other ones, among those of the command line: -a, -b... They are only for a master.
      std::vector<std::string> linkAndWork() const;

      // Without -m: COMn, /dev/... and existing files are serial ports, the rest is a host
      static bool isSerialPort (const std::string &device);

    private:
      using Text = std::shared_ptr<popl::Value<std::string>>;
      using Switch = std::shared_ptr<popl::Switch>;
      using OptionalText = std::shared_ptr<popl::Implicit<std::string>>;

      void setLink (Settings &s) const;
      void setRts (Settings &s) const;
      void setType (Settings &s) const;
      void setValues (Settings &s, const std::vector<std::string> &arguments) const;
      void checkLists (const Settings &s) const;
      void checkCount (const Settings &s) const;

      Text m_mode, m_slaves, m_references, m_count, m_type;
      Text m_pollRate, m_polls, m_timeout;
      Text m_port, m_baudrate, m_databits, m_stopbits, m_parity;
      OptionalText m_rtsAfter, m_rtsSending;
      Switch m_reportId, m_pdu, m_writeMultiple, m_bigEndian, m_once, m_quiet, m_hex;
      Switch m_maxSlave, m_broadcastReply, m_verbose;
  };
}
