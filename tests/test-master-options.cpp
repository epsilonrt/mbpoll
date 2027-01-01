// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "check.h"
#include "mbpoll2/master-options.h"
#include "throws.h"

#include <cstdio>
#include <fstream>

using namespace mbpoll;
using List = std::vector<int>;

static Settings parse (std::vector<const char *> arguments) {
  popl::OptionParser parser;
  MasterOptions options;

  arguments.insert (arguments.begin(), "mbpoll2");
  parser.set_strict();
  options.addTo (parser);
  parser.parse (static_cast<int> (arguments.size()), arguments.data());
  return options.settings (parser.non_option_args());
}

static bool refuses (const std::vector<const char *> &arguments, const std::string &text) {
  return refused ([&] { parse (arguments); }, text);
}

static void link() {
  Settings s = parse ({"plc1"});
  CHECK (s.mode == Mode::Tcp && s.device == "plc1" && s.service == "502" && s.timeout == 1);
  CHECK (s.slaves == List ({1}) && s.references == List ({1}) && s.count == 1 && s.polls == 0);
  CHECK (s.table == Table::HoldingRegister && s.pollRate == 1000 && !s.isWriting());

  s = parse ({"/dev/ttyUSB0"});
  CHECK (s.mode == Mode::Rtu && s.baudrate == 19200 && s.parity == 'E' && s.stopbits == 1);
  s = parse ({"-b", "38400", "-P", "none", "COM5"});
  CHECK (s.mode == Mode::Rtu && s.baudrate == 38400 && s.parity == 'N' && s.stopbits == 2);
  s = parse ({"-Pnone", "-s1", "COM5"});
  CHECK (s.parity == 'N' && s.stopbits == 1);
  s = parse ({"-P", "Odd", "-s", "2", "-d", "8", "COM5"});
  CHECK (s.parity == 'O' && s.stopbits == 2);

  // Without -m
  for (const char *port : {"COM1", "com12", "\\\\.\\COM12", "/dev/ttyS0", "/dev/serial/by-id/x"}) {
    CHECK (MasterOptions::isSerialPort (port));
  }
  for (const char *host : {"server1", "plc.example.com", "company", "com", "192.168.1.1", "::1", "."}) {
    CHECK (!MasterOptions::isSerialPort (host));
  }
  std::ofstream ("a-port") << "";
  CHECK (parse ({"a-port"}).mode == Mode::Rtu);
  std::remove ("a-port");
  CHECK (parse ({"a-port"}).mode == Mode::Tcp);
  CHECK (parse ({"-m", "RTU", "a-port"}).mode == Mode::Rtu);
  CHECK (parse ({"-m", "tcp", "-p", "1502", "COM1"}).service == "1502");

  CHECK (refuses ({}, "device or host parameter missing"));
  CHECK (refuses ({"-m", "ascii", "h"}, "Illegal mode: ascii"));
  CHECK (refuses ({"-d", "7", "COM1"}, "ASCII"));
  CHECK (refuses ({"-s", "3", "COM1"}, "Illegal rtu stop bits: 3"));
  CHECK (refuses ({"-P", "e", "COM1"}, "Illegal rtu parity: e"));
  CHECK (refuses ({"-b", "300", "COM1"}, "rtu baudrate out of range (300)"));
  CHECK (refuses ({"-o", "0.001", "h"}, "timeout out of range"));
  CHECK (refuses ({"-l", "50", "h"}, "poll rate out of range (50)"));

  // RTS
  CHECK (parse ({"COM1"}).rts == Rts::None);
  CHECK (parse ({"-R", "COM1"}).rts == Rts::AfterSending);
  CHECK (parse ({"-1F", "COM1"}).rts == Rts::Sending);
  CHECK (refuses ({"-R", "-F", "COM1"}, "together"));

  // The port, or a GPIO line: LINE or CHIP:LINE, never the next argument
  CHECK (!parse ({"-R", "COM1"}).rtsGpio);
  s = parse ({"-1R7", "COM1"});
  CHECK (s.rts == Rts::AfterSending && s.rtsGpio && s.rtsGpio->chip == 0 && s.rtsGpio->offset == 7);
  s = parse ({"-F1:203", "COM1"});
  CHECK (s.rts == Rts::Sending && s.rtsGpio && s.rtsGpio->chip == 1 && s.rtsGpio->offset == 203);
  s = parse ({"--rts-after=1:08", "COM1"});
  CHECK (s.rtsGpio && s.rtsGpio->chip == 1 && s.rtsGpio->offset == 8);
  CHECK (refuses ({"-RGPIO7", "COM1"}, "GPIO line"));
  CHECK (refuses ({"-R-1", "COM1"}, "GPIO line"));
  CHECK (refuses ({"-R1:", "COM1"}, "GPIO line"));
  CHECK (refuses ({"-R:7", "COM1"}, "GPIO chip"));
  CHECK (refuses ({"-R1:2:3", "COM1"}, "GPIO line"));
}

static void reading() {
  Settings s = parse ({"-a", "32,33,36:40", "-r", "10", "-c", "5", "-t", "3:hex", "-1", "h"});
  CHECK (s.slaves == List ({32, 33, 36, 37, 38, 39, 40}) && s.references == List ({10}));
  CHECK (s.count == 5 && s.table == Table::InputRegister && s.polls == 1);
  CHECK (s.type.format() == DataType::Format::Hex);
  // Options after the host, long names, last value of a repeated option
  s = parse ({"h", "--slave=2", "--reference", "7", "--type", "4:FLOAT", "-B", "-a3", "--polls=4"});
  CHECK (s.slaves == List ({3}) && s.references == List ({7}) && s.polls == 4);
  CHECK (s.type.description() == "32-bit float (big endian)");
  s = parse ({"-t0", "-0qxvWQX", "-r", "0", "h"});
  CHECK (s.table == Table::Coil && s.pduAddressing && s.quiet && s.hexReferences && s.verbose);
  CHECK (s.writeMultiple && s.maxSlaveQuirk && s.broadcastReplyQuirk);

  CHECK (refuses ({"-t", "2", "h"}, "Illegal function: 2"));
  CHECK (refuses ({"-t", "4float", "h"}, "Illegal function"));
  CHECK (refuses ({"-t", "4:", "h"}, "Illegal format"));
  CHECK (parse ({"-c", "125", "h"}).count == 125);
  CHECK (parse ({"-c", "62", "-t", "4:int", "h"}).count == 62);
  CHECK (parse ({"-c", "31", "-t", "4:double", "h"}).count == 31);
  CHECK (parse ({"-c", "125", "-t", "1:float", "h"}).count == 125); // the format has no effect
  CHECK (refuses ({"-c", "126", "h"}, "out of range"));
  CHECK (refuses ({"-c", "63", "-t", "4:int", "h"}, "62 at most for 32-bit values"));
  CHECK (refuses ({"-c", "32", "-t", "4:double", "h"}, "31 at most for 64-bit values"));
  CHECK (refuses ({"-c", "2", "-r", "1,5", "h"}, "list of references"));
  CHECK (refuses ({"-1", "-N", "3", "h"}, "together"));
  CHECK (refuses ({"-N", "0", "h"}, "number of polls out of range (0)"));

  // Addresses and references
  CHECK (parse ({"-r", "65536", "h"}).references == List ({65536}));
  CHECK (refuses ({"-r", "0", "h"}, "start reference out of range (0)"));
  CHECK (refuses ({"-0", "-r", "65536", "h"}, "start reference out of range (65536)"));
  CHECK (parse ({"-a", "0", "h"}).slaves == List ({0}));
  CHECK (parse ({"-a", "255", "h"}).slaves == List ({255}));
  CHECK (refuses ({"-a", "0", "COM1"}, "slave address out of range (0)"));
  CHECK (refuses ({"-a", "248", "COM1"}, "needs -Q"));
  CHECK (refuses ({"-a", "255", "COM1"}, "needs -Q"));
  CHECK (parse ({"-Q", "-a", "0,248,255", "COM1"}).slaves == List ({0, 248, 255}));
  CHECK (refuses ({"-Q", "-a", "256", "h"}, "slave address out of range (256)"));

  CHECK (parse ({"-u", "COM1"}).reportSlaveId);
  CHECK (refuses ({"-u", "h"}, "-u is available only in RTU mode"));
  CHECK (refuses ({"-u", "-a", "1,2", "COM1"}, "slave address list only for reading"));
}

static void writing() {
  Settings s = parse ({"-r", "5", "h", "10", "0x20"});
  CHECK (s.isWriting() && s.count == 2 && s.registers == std::vector<uint16_t> ({10, 32}));
  s = parse ({"-t4:int", "h", "--", "123", "-1568"});
  CHECK (s.count == 2 && s.registers == std::vector<uint16_t> ({123, 0, 0xF9E0, 0xFFFF}));
  s = parse ({"-t", "0", "h", "1", "0", "1"});
  CHECK (s.count == 3 && s.bits == std::vector<bool> ({true, false, true}) && s.registers.empty());

  CHECK (refuses ({"-t", "0", "h", "2"}, "data out of range (2)"));
  CHECK (refuses ({"-t", "1", "h", "1"}, "read-only"));
  CHECK (refuses ({"-t", "3", "h", "1"}, "read-only"));
  CHECK (refuses ({"-t", "4:string", "h", "a"}, "only for output"));
  CHECK (refuses ({"-c", "1", "h", "1"}, "-c parameter"));
  CHECK (refuses ({"-N", "2", "h", "1"}, "-N parameter"));
  CHECK (refuses ({"-a", "1,2", "h", "1"}, "slave address list only for reading"));
  CHECK (refuses ({"-r", "1,2", "h", "1"}, "start ref list only for reading"));
}

int main() {
  link();
  reading();
  writing();
  return 0;
}
