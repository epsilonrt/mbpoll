// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// The program against a Modbus server, in TCP and on a simulated serial line
#include "device.h"
#include "mbpoll2/mbpoll2.h"
#ifdef MBPOLL_TEST_RTU
#include "fake-rts-gpio.h"
#include <serial-line.h>
#endif

#include <atomic>
#include <chrono>
#include <sstream>

namespace {

  struct Result {
    int code;
    std::string out;
    std::string err;
  };

  Result run (std::vector<std::string> arguments,
              std::function<bool()> stopped = [] { return false; }) {
    std::ostringstream out, err;
    std::vector<const char *> argv {"mbpoll2"};
    for (const std::string &a : arguments) {
      argv.push_back (a.c_str());
    }
    const int code = mbpoll::Mbpoll2 (out, err, stopped).run (static_cast<int> (argv.size()), argv.data());
    return {code, out.str(), err.str()};
  }

  bool contains (const std::string &text, const std::string &part) {
    if (text.find (part) == std::string::npos) {
      std::cerr << "\"" << part << "\" is not in:\n" << text << std::endl;
      return false;
    }
    return true;
  }

  // Same behaviour on both links, which are the last arguments
  void readAndWrite (Device &device, const std::vector<std::string> &link) {
    const auto poll = [&link] (std::vector<std::string> arguments, std::vector<std::string> values = {}) {
      arguments.insert (arguments.end(), link.begin(), link.end());
      if (!values.empty()) {
        arguments.push_back ("--");
        arguments.insert (arguments.end(), values.begin(), values.end());
      }
      return run (arguments);
    };

    Result r = poll ({"-1", "-a", "10", "-c", "2"});
    CHECK (r.code == 0 && r.out == "[1]: \t1010\n[2]: \t2010\n");
    CHECK (contains (r.err, "ABSOLUTELY NO WARRANTY") && contains (r.err, "Communication"));
    CHECK (contains (r.err, "-- Polling slave 10..."));

    // Only the values with -q, the first reference is 0 with -0
    r = poll ({"-1q0x", "-a10", "-r", "10,11,20", "-t3:hex"});
    CHECK (r.code == 0 && r.out == "[0x000A]: \t0x5445\n[0x000B]: \t0x7334\n[0x0014]: \t0x899B\n");
    CHECK (r.err == "-- Polling slave 10...\n");
    r = poll ({"-1", "-a", "10", "-t", "0", "-r", "2", "-c", "3"});
    CHECK (r.code == 0 && r.out == "[2]: \t0\n[3]: \t1\n[4]: \t0\n");
    r = poll ({"-1", "-a", "10", "-t", "1", "-r", "199,200"});
    CHECK (r.code == 0 && r.out == "[199]: \t0\n[200]: \t1\n");

    // With several slaves, their number is given with the values
    r = poll ({"-1", "-a", "10:12"});
    CHECK (r.code == 0 && r.out == "-- Polling slave 10...\n[1]: \t1010\n-- Polling slave 11...\n"
           "[1]: \t1011\n-- Polling slave 12...\n[1]: \t1012\n");

    // An exception of the slave, and the next values are still read
    r = poll ({"-1", "-a", "10", "-r", "1,500,2"});
    CHECK (r.code == 1 && r.out == "[1]: \t1010\n[2]: \t2010\n");
    CHECK (contains (r.err, "Read output (holding) register failed: Illegal data address\n"));

    // Number of polls
    r = poll ({"-N", "3", "-l", "100", "-a", "10"});
    CHECK (r.code == 0 && r.out == "[1]: \t1010\n[1]: \t1010\n[1]: \t1010\n");
    CHECK (contains (r.err, "3 frames transmitted, 3 received, 0 errors, 0.0% frame loss"));

    // Writing
    r = poll ({"-a", "10", "-r", "100"}, {"77"});
    CHECK (r.code == 0 && r.out.empty() && contains (r.err, "Written 1 references.\n"));
    CHECK (device.reg (100) == 77);
    r = poll ({"-W", "-a", "10", "-r", "100"}, {"78"});
    CHECK (r.code == 0 && device.reg (100) == 78);
    r = poll ({"-a", "10", "-r", "101", "-t", "4:int"}, {"-2", "65536"});
    CHECK (r.code == 0 && contains (r.err, "Written 2 references.\n"));
    CHECK (device.reg (101) == 0xFFFE && device.reg (102) == 0xFFFF);
    CHECK (device.reg (103) == 0 && device.reg (104) == 1);
    r = poll ({"-a", "10", "-r", "110", "-t", "4:double", "-B"}, {"-2.5"});
    CHECK (r.code == 0 && device.reg (110) == 0xC004 && device.reg (113) == 0);
    r = poll ({"-1", "-a", "10", "-r", "110", "-t", "4:double", "-B"});
    CHECK (r.code == 0 && r.out == "[110]: \t-2.5\n");
    r = poll ({"-a", "10", "-r", "1", "-t", "0"}, {"1"});
    CHECK (r.code == 0 && device.coil (1));
    r = poll ({"-a", "10", "-r", "1", "-t", "0"}, {"0", "1", "0"});
    CHECK (r.code == 0 && !device.coil (1) && device.coil (2) && !device.coil (3));
    r = poll ({"-a", "10", "-r", "500"}, {"1"});
    CHECK (r.code == 1 && contains (r.err, "Write output (holding) register failed: Illegal data address"));

    // Ctrl-C: a pause of one hour is interrupted
    std::atomic<int> calls (0);
    std::vector<std::string> arguments {"-l", "3600000", "-a", "10"};
    arguments.insert (arguments.end(), link.begin(), link.end());
    r = run (arguments, [&calls] { return ++calls > 20; });
    CHECK (r.code == 0 && r.out == "[1]: \t1010\n");
    CHECK (contains (r.err, "1 frames transmitted, 1 received") && contains (r.err, "Have a nice day !"));

    // The frames of the verbose mode are not mixed with the values
    r = poll ({"-1qv", "-a", "10"});
    CHECK (r.code == 0 && r.out == "[1]: \t1010\n" && contains (r.err, "[0A][03]"));
  }

  void failures() {
    Result r = run ({"-1", "-p", "15139", "-o", "5", "127.0.0.1"});
    CHECK (r.code == 1 && r.out.empty());
    CHECK (contains (r.err, "Communication.........: 127.0.0.1, port 15139, t/o 5.00 s"));
    CHECK (contains (r.err, "mbpoll2: Connection failed: 127.0.0.1:15139: "));
    r = run ({"-1q", "-m", "rtu", "/no/such/port"});
    CHECK (r.code == 1 && r.err.find ("mbpoll2: Connection failed: /no/such/port: ") == 0);
#ifdef _WIN32
    r = run ({"-1q", "-R7", "COM250"});
    CHECK (r.code == 1 && contains (r.err, "mbpoll2: Connection failed: COM250: "));
    CHECK (contains (r.err, "it needs Linux 5.10 or later"));
#endif
  }
}

int main() {
  {
    Device device (Modbus::Tcp, "127.0.0.1", "15130");
    readAndWrite (device, {"-p", "15130", "127.0.0.1"});
  }
#ifdef MBPOLL_TEST_RTU
  {
    SerialLine line;
    Device device (Modbus::Rtu, line.port (0), "115200E1");
    readAndWrite (device, {"-b", "115200", line.port (1)});

    // Description of the slave: not in TCP
    Result r = run ({"-u", "-a", "10", "-b", "115200", line.port (1)});
    CHECK (contains (r.err, "report slave id"));
    CHECK (r.code == 0 ? contains (r.out, "Status: On") : contains (r.err, "Report slave ID failed"));

    // A GPIO line gives the direction: high when sending with -R, low with -F, and in reception
    // before the first request and after the last one
    r = run ({"-N2", "-l100", "-R7", "-a", "10", "-b", "115200", line.port (1)});
    CHECK (r.code == 0 && r.out == "[1]: \t1010\n[1]: \t1010\n");
    CHECK (contains (r.err, "RTS...................: fake0 line 7, high when sending\n"));
    CHECK (rtsLevels == "LHLHL.");
    r = run ({"-1", "-F1:12", "-a", "10", "-b", "115200", line.port (1)});
    CHECK (r.code == 0 && r.out == "[1]: \t1010\n");
    CHECK (contains (r.err, "RTS...................: fake1 line 12, low when sending\n"));
    CHECK (rtsLevels == "HLH.");

    // A slave that does not exist
    r = run ({"-1", "-o", "0.2", "-a", "20", "-b", "115200", line.port (1)});
    CHECK (r.code == 1 && r.out.empty() && contains (r.err, "timed out"));

    // Broadcast: all the slaves write, none responds
    r = run ({"-Q", "-a", "0", "-r", "150", "-o", "0.2", "-b", "115200", line.port (1), "55"});
    CHECK (r.code == 0 && contains (r.err, "Written 1 references."));
    CHECK (device.reg (150) == 55);
  }
#endif
  failures();
  return 0;
}
