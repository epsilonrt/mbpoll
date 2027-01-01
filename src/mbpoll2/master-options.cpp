// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/master-options.h"
#include "core/number.h"
#include "core/syntax-error.h"

#include <climits>
#include <sys/stat.h>

namespace mbpoll {

  namespace {

    constexpr int MinPollRate = 100;
    constexpr double MinTimeout = 0.01, MaxTimeout = 10;

    int integer (const std::string &name, const std::string &text, int min, int max) {
      return static_cast<int> (parseInteger (name, text, min, max));
    }
  }

  void MasterOptions::addTo (popl::OptionParser &parser) {
    const auto text = [&parser] (const char *s, const char *l, const char *help, const char *def = "") {
      return parser.add<popl::Value<std::string>> (s, l, help, def);
    };
    const auto flag = [&parser] (const char *s, const char *l, const char *help) {
      return parser.add<popl::Switch> (s, l, help);
    };

    m_mode = text ("m", "mode", "rtu or tcp. By default, rtu for COMn, /dev/... and existing\n"
                   "files, tcp for the rest");
    m_values.addTo (parser, "slave address, 1-247 for rtu, 0-247 and 255 for tcp.\n"
                    "For reading, a list: 32,33,36:40. 248 to 255 need -Q,\n"
                    "as 0 for rtu: it writes to all the slaves, without any\n"
                    "response (broadcast)");
    m_reportId = flag ("u", "report-id", "read the description of the slave (rtu only)");
    m_writeMultiple = flag ("W", "write-multiple",
                            "write a single register with the function 16, not 6");
    m_once = flag ("1", "once", "poll only once");
    m_polls = text ("N", "polls", "stop after this number of polls");
    m_pollRate = text ("l", "poll-rate", "time between two polls in ms, 100 or more", "1000");
    m_timeout = text ("o", "timeout", "time-out in seconds, 0.01-10", "1");
    m_quiet = flag ("q", "quiet", "do not display the settings");
    m_hex = flag ("x", "hex-reference", "display the references in hexadecimal");
    m_maxSlave = flag ("Q", "max-slave", "accept the slave addresses 0 to 255");
    m_broadcastReply = flag ("X", "broadcast-reply",
                             "expect a response to a write request to the address 0");
    m_port = text ("p", "port", "tcp: port number or service", "502");
    m_baudrate = text ("b", "baudrate", "rtu: 1200-921600", "19200");
    m_databits = text ("d", "databits", "rtu: only 8", "8");
    m_stopbits = text ("s", "stopbits", "rtu: 1 or 2. By default 1, or 2 without parity, as\n"
                       "Modbus requires");
    m_parity = text ("P", "parity", "rtu: none, even or odd. Many devices without parity use\n"
                     "only one stop bit: -P none -s 1", "even");
    m_rtsAfter = parser.add<popl::Implicit<std::string>> ("R", "rts-after",
                 "rtu: RS-485 driver, RTS is on after sending: its level is\n"
                 "high when sending. On Linux, a GPIO line may replace the\n"
                 "RTS of the port, without space: -R7 is the line 7 of\n"
                 "gpiochip0, -R1:7 that of gpiochip1. gpioinfo gives their\n"
                 "numbers, see the manual page", "");
    m_rtsSending = parser.add<popl::Implicit<std::string>> ("F", "rts-sending",
                   "rtu: RS-485 driver, RTS is on when sending: its level is\n"
                   "low when sending. Same GPIO lines as -R", "");
    m_verbose = flag ("v", "verbose", "display the exchanged frames and other details");
  }

  bool MasterOptions::isSerialPort (const std::string &device) {
    const std::string name = lowerCase (device);

    if (name.compare (0, 5, "/dev/") == 0) {
      return true;
    }
    const size_t com = name.compare (0, 4, "\\\\.\\") == 0 ? 4 : 0;
    if (name.size() > com + 3 && name.compare (com, 3, "com") == 0 &&
        name.find_first_not_of ("0123456789", com + 3) == std::string::npos) {
      return true;
    }
    // e.g. a link to a port. A directory may have the name of a host.
    struct stat st;
    return ::stat (device.c_str(), &st) == 0 && (st.st_mode & S_IFMT) != S_IFDIR;
  }

  std::vector<std::string> MasterOptions::linkAndWork() const {
    std::vector<std::string> names;
    std::vector<std::shared_ptr<popl::Option>> options = m_values.all();
    options.insert (options.begin(), m_mode);
    options.insert (options.end(), {
      m_reportId, m_writeMultiple, m_once, m_polls, m_pollRate, m_timeout, m_hex, m_maxSlave,
      m_broadcastReply, m_port, m_baudrate, m_databits, m_stopbits, m_parity, m_rtsAfter,
      m_rtsSending});
    for (const auto &option : options) {
      if (option->is_set()) {
        names.push_back (std::string ("-") + option->short_name());
      }
    }
    return names;
  }

  Settings MasterOptions::settings (const std::vector<std::string> &arguments) const {
    Settings s;
    std::vector<std::string> data;

    // With -u, they are ignored as in mbpoll 1
    if (arguments.size() > 1 && !m_reportId->is_set()) {
      data.assign (arguments.begin() + 1, arguments.end());
    }
    static_cast<Values &> (s) = m_values.values (data);
    s.reportSlaveId = m_reportId->is_set();
    s.writeMultiple = m_writeMultiple->is_set();
    s.pollRate = integer ("poll rate", lastValue (m_pollRate), MinPollRate, INT_MAX);
    s.timeout = parseReal ("timeout", lastValue (m_timeout), MinTimeout, MaxTimeout);
    if (m_once->is_set() && m_polls->is_set()) {
      throw SyntaxError ("-1 and -N cannot be used together");
    }
    if (m_polls->is_set()) {
      s.polls = integer ("number of polls", lastValue (m_polls), 1, INT_MAX);
    }
    else if (m_once->is_set()) {
      s.polls = 1;
    }
    s.maxSlaveQuirk = m_maxSlave->is_set();
    s.broadcastReplyQuirk = m_broadcastReply->is_set();
    s.quiet = m_quiet->is_set();
    s.hexReferences = m_hex->is_set();
    s.verbose = m_verbose->is_set();

    if (arguments.empty()) {
      throw SyntaxError ("device or host parameter missing");
    }
    s.device = arguments.front();
    setLink (s);
    if (s.reportSlaveId && s.mode != Mode::Rtu) {
      throw SyntaxError ("-u is available only in RTU mode");
    }
    if (s.isWriting()) {
      checkWriting (s);
    }
    checkSlaves (s);
    return s;
  }

  void MasterOptions::setLink (Settings &s) const {
    if (m_mode->is_set()) {
      s.mode = parseChoice ("mode", lastValue (m_mode), {"rtu", "tcp"}) == 0 ? Mode::Rtu
               : Mode::Tcp;
    }
    else {
      s.mode = isSerialPort (s.device) ? Mode::Rtu : Mode::Tcp;
    }
    s.service = lastValue (m_port);

    // Checked even for tcp, as in mbpoll 1
    s.baudrate = integer ("rtu baudrate", lastValue (m_baudrate), 1200, 921600);
    if (parseChoice ("rtu data bits", lastValue (m_databits), {"8", "7"}) != 0) {
      throw SyntaxError ("7 data bits are only for Modbus ASCII, which is not supported");
    }
    s.parity = "NEO"[parseChoice ("rtu parity", lastValue (m_parity), {"none", "even", "odd"})];
    s.stopbits = s.parity == 'N' ? 2 : 1;
    if (m_stopbits->is_set()) {
      s.stopbits = 1 + parseChoice ("rtu stop bits", lastValue (m_stopbits), {"1", "2"});
    }
    setRts (s);
  }

  void MasterOptions::setRts (Settings &s) const {
    if (m_rtsAfter->is_set() && m_rtsSending->is_set()) {
      throw SyntaxError ("-R and -F cannot be used together");
    }
    if (!m_rtsAfter->is_set() && !m_rtsSending->is_set()) {
      return;
    }
    s.rts = m_rtsAfter->is_set() ? Rts::AfterSending : Rts::Sending;

    // LINE or CHIP:LINE, in decimal: gpioinfo aligns the numbers
    const std::string text = lastValue (m_rtsAfter->is_set() ? m_rtsAfter : m_rtsSending);
    if (!text.empty()) {
      const size_t colon = text.find (':');
      const auto number = [] (const char *name, const std::string &digits) {
        return static_cast<int> (parseInteger (name, digits, 0, UINT16_MAX, 10));
      };
      s.rtsGpio = colon == std::string::npos ? GpioLine {0, number ("GPIO line", text)}
                 : GpioLine {number ("GPIO chip", text.substr (0, colon)),
                             number ("GPIO line", text.substr (colon + 1))};
    }
  }

  void MasterOptions::checkWriting (const Settings &s) const {
    if (m_polls->is_set()) {
      throw SyntaxError ("-N parameter must not be specified for writing");
    }
    if (s.table == Table::DiscreteInput || s.table == Table::InputRegister) {
      throw SyntaxError ("Unable to write read-only element");
    }
  }

  void MasterOptions::checkSlaves (const Settings &s) const {
    // In TCP, 0 and 255 often are the device itself
    checkRange ("slave address", s.slaves, s.mode == Mode::Rtu && !s.maxSlaveQuirk ? 1 : 0, 255);
    if (!s.maxSlaveQuirk) {
      for (const int slave : s.slaves) {
        if (slave > 247 && !(s.mode == Mode::Tcp && slave == 255)) {
          throw SyntaxError ("slave address " + std::to_string (slave) + " needs -Q");
        }
      }
    }
    if (s.slaves.size() > 1 && s.reportSlaveId) {
      throw SyntaxError ("You can give a slave address list only for reading");
    }
  }
}
