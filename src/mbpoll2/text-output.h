// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "mbpoll2/settings.h"

#include <iosfwd>
#include <string>
#include <vector>

namespace mbpoll {

  struct Statistics {
    int transmitted = 0;
    int received = 0;
    int errors = 0;
  };

  // Displays the work of a master, with the texts of mbpoll 1: the values on "out", the rest on
  // "err". In a terminal both are mixed, so each function leaves nothing in the buffers.
  class TextOutput {
    public:
      TextOutput (const Settings &settings, std::ostream &out, std::ostream &err);

      void hello();
      void settings (const std::string &rtsGpio = "");
      void link (const std::string &rtsGpio = "");
      void polling (int slave);
      void registers (int reference, const uint16_t *values);
      void bits (int reference, const bool *values);
      void written();
      void slaveReport (const std::vector<uint8_t> &report);
      void error (const std::string &text);
      void message (const std::string &text);
      void end (const Statistics &statistics, bool interrupted);

    private:
      std::string reference (int reference) const;

      const Settings &m_settings;
      std::ostream &m_out;
      std::ostream &m_err;
  };

  // Name of a table in the messages, e.g. "output (holding) register"
  std::string tableName (Table table);
}
