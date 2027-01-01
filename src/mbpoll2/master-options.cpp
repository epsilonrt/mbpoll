// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/master-options.h"
#include "core/number.h"
#include "core/syntax-error.h"

#include <climits>
#include <initializer_list>
#include <sys/stat.h>

namespace mbpoll {

  namespace {

    constexpr int MaxReference = 65536;
    constexpr int MaxRegisters = 125; // in a request
    constexpr int MinPollRate = 100;
    constexpr double MinTimeout = 0.01, MaxTimeout = 10;

    // The last one if the option is repeated, as in mbpoll 1
    template <class Option>
    std::string last (const Option &option) {
      return option->value (option->count() - 1);
    }

    int integer (const std::string &name, const std::string &text, int min, int max) {
      return static_cast<int> (parseInteger (name, text, min, max));
    }

    void checkRange (const std::string &name, const std::vector<int> &list, int min, int max) {
      for (const int i : list) {
        if (i < min || i > max) {
          throw SyntaxError (name + " out of range (" + std::to_string (i) + ")");
        }
      }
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
    m_slaves = text ("a", "slave", "slave address, 1-247 for rtu, 0-247 and 255 for tcp.\n"
                     "For reading, a list: 32,33,36:40. 248 to 255 need -Q,\n"
                     "as 0 for rtu: it writes to all the slaves, without any\n"
                     "response (broadcast)", "1");
    m_references = text ("r", "reference", "start reference; for reading, a list: 1,5,10:20.\n"
                         "The first one is 1: -r 10 is the address 9 of the Modbus\n"
                         "protocol. If the manual of your device starts at 0, add -0", "1");
    m_count = text ("c", "count", "number of values to read, 1-125, 62 at most for 32-bit\n"
                    "values and 31 for 64-bit values", "1");
    m_type = text ("t", "type", "type of data:\n"
                   "0  discrete output (coil)\n"
                   "1  discrete input\n"
                   "3  input register, 16 bits\n"
                   "4  output (holding) register, 16 bits\n"
                   "with the display of the registers, e.g. 4:float\n"
                   ":int16 :hex :string           16 bits\n"
                   ":int :float                   32 bits\n"
                   ":int64 :uint64 :double        64 bits", "4");
    m_bigEndian = flag ("B", "big-endian", "32 and 64-bit values: the first register has the most\n"
                        "significant bits");
    m_reportId = flag ("u", "report-id", "read the description of the slave (rtu only)");
    m_pdu = flag ("0", "pdu", "the first reference is 0 (PDU addressing) instead of 1");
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

    for (const auto &option : std::initializer_list<std::shared_ptr<popl::Option>> {
           m_mode, m_slaves, m_references, m_count, m_type, m_bigEndian, m_reportId, m_pdu,
           m_writeMultiple, m_once, m_polls, m_pollRate, m_timeout, m_hex, m_maxSlave,
           m_broadcastReply, m_port, m_baudrate, m_databits, m_stopbits, m_parity, m_rtsAfter,
           m_rtsSending}) {
      if (option->is_set()) {
        names.push_back (std::string ("-") + option->short_name());
      }
    }
    return names;
  }

  Settings MasterOptions::settings (const std::vector<std::string> &arguments) const {
    Settings s;

    setType (s);
    if (m_slaves->is_set()) {
      s.slaves = parseNumberList ("slave address", last (m_slaves));
    }
    if (m_references->is_set()) {
      s.references = parseNumberList ("start reference", last (m_references));
    }
    if (m_count->is_set()) {
      s.count = integer ("number of values", last (m_count), 1, MaxRegisters);
    }
    s.pduAddressing = m_pdu->is_set();
    s.reportSlaveId = m_reportId->is_set();
    s.writeMultiple = m_writeMultiple->is_set();
    s.pollRate = integer ("poll rate", last (m_pollRate), MinPollRate, INT_MAX);
    s.timeout = parseReal ("timeout", last (m_timeout), MinTimeout, MaxTimeout);
    if (m_once->is_set() && m_polls->is_set()) {
      throw SyntaxError ("-1 and -N cannot be used together");
    }
    if (m_polls->is_set()) {
      s.polls = integer ("number of polls", last (m_polls), 1, INT_MAX);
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
    if (!s.reportSlaveId) {
      setValues (s, {arguments.begin() + 1, arguments.end()});
    }
    checkLists (s);
    return s;
  }

  void MasterOptions::setType (Settings &s) const {
    const std::string text = last (m_type);
    const size_t colon = text.find (':');
    const int table = integer ("function", text.substr (0, colon), INT_MIN, INT_MAX);

    if (table != 0 && table != 1 && table != 3 && table != 4) {
      throw SyntaxError ("Illegal function: " + std::to_string (table));
    }
    s.table = static_cast<Table> (table);
    s.type = DataType (colon == std::string::npos ? DataType::Format::Decimal
                       : DataType::parseFormat (text.substr (colon + 1)),
                       m_bigEndian->is_set() ? Modbus::EndianBigBig : Modbus::EndianBigLittle);
  }

  void MasterOptions::setLink (Settings &s) const {
    if (m_mode->is_set()) {
      s.mode = parseChoice ("mode", last (m_mode), {"rtu", "tcp"}) == 0 ? Mode::Rtu : Mode::Tcp;
    }
    else {
      s.mode = isSerialPort (s.device) ? Mode::Rtu : Mode::Tcp;
    }
    s.service = last (m_port);

    // Checked even for tcp, as in mbpoll 1
    s.baudrate = integer ("rtu baudrate", last (m_baudrate), 1200, 921600);
    if (parseChoice ("rtu data bits", last (m_databits), {"8", "7"}) != 0) {
      throw SyntaxError ("7 data bits are only for Modbus ASCII, which is not supported");
    }
    s.parity = "NEO"[parseChoice ("rtu parity", last (m_parity), {"none", "even", "odd"})];
    s.stopbits = s.parity == 'N' ? 2 : 1;
    if (m_stopbits->is_set()) {
      s.stopbits = 1 + parseChoice ("rtu stop bits", last (m_stopbits), {"1", "2"});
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
    const std::string text = last (m_rtsAfter->is_set() ? m_rtsAfter : m_rtsSending);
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

  void MasterOptions::setValues (Settings &s, const std::vector<std::string> &arguments) const {
    if (arguments.empty()) {
      checkCount (s);
      return;
    }
    if (m_count->is_set()) {
      throw SyntaxError ("-c parameter must not be specified for writing");
    }
    if (m_polls->is_set()) {
      throw SyntaxError ("-N parameter must not be specified for writing");
    }
    if (s.table == Table::DiscreteInput || s.table == Table::InputRegister) {
      throw SyntaxError ("Unable to write read-only element");
    }
    for (const std::string &text : arguments) {
      if (s.table == Table::Coil) {
        s.bits.push_back (parseInteger ("data", text, 0, 1, 10) != 0);
      }
      else {
        s.type.append (s.registers, text);
      }
    }
    s.count = static_cast<int> (arguments.size());
  }

  void MasterOptions::checkCount (const Settings &s) const {
    if (s.count > 1 && s.references.size() > 1) {
      throw SyntaxError ("-c parameter must not be specified with a list of references");
    }
    const int max = MaxRegisters / s.valueSize();
    if (s.count > max) {
      throw SyntaxError ("number of values out of range (" + std::to_string (s.count) + "), " +
                         std::to_string (max) + " at most for " +
                         std::to_string (16 * s.valueSize()) + "-bit values");
    }
  }

  void MasterOptions::checkLists (const Settings &s) const {
    // In TCP, 0 and 255 often are the device itself
    checkRange ("slave address", s.slaves, s.mode == Mode::Rtu && !s.maxSlaveQuirk ? 1 : 0, 255);
    if (!s.maxSlaveQuirk) {
      for (const int slave : s.slaves) {
        if (slave > 247 && !(s.mode == Mode::Tcp && slave == 255)) {
          throw SyntaxError ("slave address " + std::to_string (slave) + " needs -Q");
        }
      }
    }
    const int first = s.pduAddressing ? 0 : 1;
    checkRange ("start reference", s.references, first, MaxReference - 1 + first);

    if (s.slaves.size() > 1 && (s.isWriting() || s.reportSlaveId)) {
      throw SyntaxError ("You can give a slave address list only for reading");
    }
    if (s.references.size() > 1 && s.isWriting()) {
      throw SyntaxError ("You can give a start ref list only for reading");
    }
  }
}
