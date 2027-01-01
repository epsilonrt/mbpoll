// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/mbpoll2.h"
#include "mbpoll2/poller.h"
#include "mbpoll2/service-control.h"
#include "mbpoll2/service.h"
#include "mbpoll2/stop-signal.h"
#include "mbpoll2/text-output.h"

#include <cstdlib>
#include <memory>
#include <utility>

namespace mbpoll {

  namespace {

    // The messages of libmodbuspp go to a function. It is removed at the end, even after an
    // exception: what the function uses does not exist any more.
    struct TraceCapture {
      explicit TraceCapture (Modbus::TraceHandler handler) {
        Modbus::setTraceHandler (std::move (handler));
      }
      ~TraceCapture() { Modbus::setTraceHandler (nullptr); }
      TraceCapture (const TraceCapture &) = delete;
      TraceCapture &operator= (const TraceCapture &) = delete;
    };
  }

  Mbpoll2::Mbpoll2 (std::ostream &out, std::ostream &err, std::function<bool()> stopped)
    : Program ("mbpoll2", "[options] device|host [values...]\n"
               "       mbpoll2 -S|-G file.json [name] -f [--log-file file] [--log-level level]",
               "Reads and writes the registers of Modbus slaves, by a serial port (rtu) or by the\n"
               "network (tcp). With -S or -G, it is a Modbus server or router.\n\n"
               "  device     serial port: COM1, /dev/ttyUSB0...\n"
               "  host       name or IP address\n"
               "  values     values to write from the reference given by -r. Without any value,\n"
               "             mbpoll2 reads. Two dashes come before the negative values:\n"
               "             mbpoll2 -t 4:int /dev/ttyUSB0 -- 123 -1568 8974 -12", out, err),
      m_stopped (std::move (stopped)) {}

  void Mbpoll2::addOptions (popl::OptionParser &parser) {
    m_masterOptions.addTo (parser);
    m_serviceOptions.addTo (parser);
  }

  int Mbpoll2::execute (const std::vector<std::string> &arguments) {
    if (m_serviceOptions.isSet()) {
      return serve (arguments);
    }
    m_serviceOptions.checkUnused();
    return poll (arguments);
  }

  int Mbpoll2::poll (const std::vector<std::string> &arguments) {
    const Settings settings = m_masterOptions.settings (arguments);
    TextOutput output (settings, out(), err());

    if (!settings.quiet) {
      output.hello();
    }
    // They are written by this thread, the one that uses the master
    const TraceCapture capture (!settings.verbose ? Modbus::TraceHandler()
    : [&output] (Modbus::TraceLevel, const std::string & message) {
      output.message (message);
    });

    return Poller (settings, output, m_stopped).run() ? EXIT_SUCCESS : EXIT_FAILURE;
  }

  int Mbpoll2::serve (const std::vector<std::string> &arguments) {
    const ServiceSettings settings = m_serviceOptions.settings (arguments, m_masterOptions);
    Log log (err(), settings.logFile, settings.logLevel);
    const TraceCapture capture ([&log] (Modbus::TraceLevel level, const std::string & message) {
      const std::string prefix = level == Modbus::TraceWarning ? "WARNING " : "ERROR ";

      log.write (level == Modbus::TraceError ? LogLevel::Error
                 : level == Modbus::TraceWarning ? LogLevel::Warning : LogLevel::Debug,
                 message.compare (0, prefix.size(), prefix) == 0 ? message.substr (prefix.size())
                 : message);
    });

    catchTermination();
    try {
      Service service (settings, log, m_stopped);
      std::unique_ptr<ServiceControl> control;

      // Before the link: on a slow disk, this may take time, and the clients would wait
      try {
        control = std::make_unique<ServiceControl> (service);
        log.write (LogLevel::Info, "number " + std::to_string (control->number()) + " for mbpollctl");
      }
      catch (const std::runtime_error &e) { // the Modbus clients do not need it
        log.write (LogLevel::Warning, std::string ("mbpollctl cannot be used: ") + e.what());
      }
      service.open();
      service.run ([&control] {
        if (control) {
          control->poll();
        }
      });
    }
    catch (const std::exception &e) {
      if (!settings.logFile.empty()) { // otherwise, it would be written twice at the same place
        log.write (LogLevel::Error, e.what());
      }
      throw;
    }
    return EXIT_SUCCESS;
  }
}
