// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/mbpoll2.h"
#include "mbpoll2/poller.h"
#include "mbpoll2/text-output.h"

#include <cstdlib>
#include <utility>

namespace mbpoll {

  Mbpoll2::Mbpoll2 (std::ostream &out, std::ostream &err, std::function<bool()> stopped)
    : Program ("mbpoll2", "[options] device|host [values...]",
               "Reads and writes the registers of Modbus slaves, by a serial port (rtu) or by the\n"
               "network (tcp).\n\n"
               "  device     serial port: COM1, /dev/ttyUSB0...\n"
               "  host       name or IP address\n"
               "  values     values to write from the reference given by -r. Without any value,\n"
               "             mbpoll2 reads. Two dashes come before the negative values:\n"
               "             mbpoll2 -t 4:int /dev/ttyUSB0 -- 123 -1568 8974 -12", out, err),
      m_stopped (std::move (stopped)) {}

  void Mbpoll2::addOptions (popl::OptionParser &parser) {
    m_masterOptions.addTo (parser);
  }

  int Mbpoll2::execute (const std::vector<std::string> &arguments) {
    const Settings settings = m_masterOptions.settings (arguments);
    TextOutput output (settings, out(), err());

    if (!settings.quiet) {
      output.hello();
    }
    if (settings.verbose) {
      // They are written by this thread, the one that uses the master
      Modbus::setTraceHandler ([&output] (Modbus::TraceLevel, const std::string & message) {
        output.message (message);
      });
    }
    // Removes the function, even after an exception: "output" does not exist any more
    struct TraceGuard {
      ~TraceGuard() { Modbus::setTraceHandler (nullptr); }
    } guard;

    return Poller (settings, output, m_stopped).run() ? EXIT_SUCCESS : EXIT_FAILURE;
  }
}
