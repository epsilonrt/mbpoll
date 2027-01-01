// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Servers and routers described by JSON files, in TCP and on a simulated serial line
#include "check.h"
#include "run.h"
#ifdef MBPOLL_TEST_RTU
#include <serial-line.h>
#endif

#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <modbuspp.h>
#include <thread>

using namespace Modbus;

namespace {

  const std::string File = "test-service.json";

  void write (const std::string &text) {
    std::ofstream (File) << text;
  }

  std::string tcp (const std::string &port, const std::string &rest) {
    return "{\"mode\": \"tcp\", \"connection\": \"127.0.0.1\", \"settings\": \"" + port + "\", " + rest + "}";
  }

  const std::string Slaves = "\"slaves\": [{\"id\": 10, \"blocks\": [{\"table\": \"holding-register\", "
                             "\"quantity\": 20, \"values\": [101, 102, 103]}]}]";

  // mbpoll2 in another thread, until stop(). The constructor waits until it is in service, or ended.
  class Running {
    public:
      explicit Running (std::vector<std::string> arguments) : m_stop (false), m_serving (false), m_ended (false) {
        arguments.push_back ("-f");
        m_thread = std::thread ([this, arguments] {
          m_result = run (arguments, [this] {
            m_serving = true; // asked for the first time once the link is open
            return m_stop.load();
          });
          m_ended = true;
        });
        while (!m_serving && !m_ended) {
          std::this_thread::sleep_for (std::chrono::milliseconds (5));
        }
      }
      ~Running() { stop(); }

      const Result &stop() {
        m_stop = true;
        return wait();
      }
      const Result &wait() {
        if (m_thread.joinable()) {
          m_thread.join();
        }
        return m_result;
      }
      bool ended() const { return m_ended; }

    private:
      std::atomic<bool> m_stop, m_serving, m_ended;
      Result m_result;
      std::thread m_thread;
  };

  size_t count (const std::string &text, const std::string &part) {
    size_t n = 0;
    for (size_t i = text.find (part); i != std::string::npos; i = text.find (part, i + 1)) {
      n++;
    }
    return n;
  }

  void server() {
    write ("{\"first\": " + tcp ("15140", Slaves) + ", \"second\": " + tcp ("15141", "\"quantty\": 1, " + Slaves) + "}");
    Running mbpoll2 ({"-S", File, "second"});
    Master a (Tcp, "127.0.0.1", "15141"), b (Tcp, "127.0.0.1", "15141");
    a.addSlave (10);
    b.addSlave (10);
    CHECK (a.open());
    CHECK (b.open());
    uint16_t v[3];
    CHECK (a.slave (10).readRegisters (1, v, 3) == 3 && v[0] == 101 && v[2] == 103);
    CHECK (a.slave (10).writeRegister (5, uint16_t (77)) == 1);
    CHECK (b.slave (10).readRegisters (5, v) == 1 && v[0] == 77);
    CHECK (b.slave (10).readRegisters (500, v) == -1); // the exception is not an error of the server
    b.close();
    CHECK (a.slave (10).readRegisters (5, v) == 1 && v[0] == 77);
    std::this_thread::sleep_for (std::chrono::milliseconds (300)); // the departure of b is seen

    const Result &r = mbpoll2.stop();
    CHECK (r.code == 0 && r.out.empty());
    CHECK (contains (r.err, "info: server on 127.0.0.1, port 15141, slaves [10]\n"));
    CHECK (contains (r.err, "warning: " + File + ": unknown key \"quantty\""));
    CHECK (count (r.err, " connected\n") == 2 && contains (r.err, "info: client 127.0.0.1:"));
    CHECK (contains (r.err, " disconnected: closed by the client\n"));
    CHECK (contains (r.err, "info: stopped\n") && count (r.err, "error:") == 0);
    CHECK (count (r.err, "warning:") == 1 && count (r.err, "debug:") == 0);
  }

  void logFile() {
    const std::string log = "test-service.log";
    std::remove (log.c_str());
    write (tcp ("15142", "\"debug\": true, " + Slaves));
    for (const std::string level : {"debug", "error"}) {
      Running mbpoll2 ({"-S", File, "--log-file", log, "--log-level", level});
      Master a (Tcp, "127.0.0.1", "15142");
      uint16_t v;
      a.addSlave (10);
      CHECK (a.open());
      CHECK (a.slave (10).readRegisters (1, &v) == 1);
      const Result &r = mbpoll2.stop();
      CHECK (r.code == 0 && r.out.empty() && r.err.empty());
    }
    // The errors that end the program are in both
    write ("{");
    const Result r = run ({"-S", File, "-f", "--log-file", log});
    CHECK (r.code == 1 && contains (r.err, "mbpoll2: " + File + ": "));
    std::ostringstream text;
    text << std::ifstream (log).rdbuf();
    CHECK (contains (text.str(), "debug: ") && contains (text.str(), "[0A][03]"));
    CHECK (count (text.str(), "server on") == 1); // the level "error" has none
    CHECK (contains (text.str(), " error: " + File + ": "));
    std::remove (log.c_str());
  }

  void failures() {
    const auto fails = [] (std::vector<std::string> arguments, const std::string &error) {
      arguments.push_back ("-f");
      const Result r = run (arguments);
      // Once only, and not in the log: it would be on the same screen
      return r.code == 1 && r.out.empty() && contains (r.err, error) && count (r.err, "error:") == 0;
    };
    CHECK (fails ({"-S", "no-such-file.json"}, "mbpoll2: failed to open no-such-file.json: "));
    write ("{\"mode\": \"tcp\",");
    CHECK (fails ({"-S", File}, "mbpoll2: " + File + ": "));
    write ("{\"first\": " + tcp ("15140", Slaves) + ", \"second\": " + tcp ("15141", Slaves) + "}");
    CHECK (fails ({"-S", File}, "the name of an object is needed, among: "));
    CHECK (fails ({"-S", File, "third"}, "\"third\" is missing"));

    // The wrong option for this file
    CHECK (fails ({"-G", File, "first"}, "For a server, use -S instead of -G"));
    write (tcp ("15140", "\"masters\": [{\"name\": \"m\", \"mode\": \"tcp\", \"connection\": \"127.0.0.1\", "
                "\"settings\": \"15141\", \"slaves\": [{\"id\": 10}]}]"));
    CHECK (fails ({"-S", File}, "For a router, use -G instead of -S"));

    // Port already in use, port that does not exist
    Server other (Tcp, "127.0.0.1", "15143");
    other.addSlave (1);
    CHECK (other.open());
    write (tcp ("15143", Slaves));
    CHECK (fails ({"-S", File}, "mbpoll2: Cannot open the server: 127.0.0.1:15143: "));
    write ("{\"mode\": \"rtu\", \"connection\": \"/no/such/port\", \"settings\": \"38400E1\", " + Slaves + "}");
    CHECK (fails ({"-S", File}, "mbpoll2: Cannot open the server: /no/such/port: "));
  }

  void router() {
    Server slave (Tcp, "127.0.0.1", "15144");
    slave.addSlave (10).setBlock (HoldingRegister, 5);
    CHECK (slave.open() && slave.run());
    write (tcp ("15145", "\"masters\": [{\"name\": \"m\", \"mode\": \"tcp\", \"connection\": \"127.0.0.1\", "
                "\"settings\": \"15144\", \"response-timeout\": 100, \"recovery-link\": true, "
                "\"slaves\": [{\"id\": 10}, {\"id\": 11}]}]"));
    Running mbpoll2 ({"-G", File});
    Master a (Tcp, "127.0.0.1", "15145");
    a.addSlave (10);
    a.addSlave (11);
    a.setResponseTimeout (3);
    CHECK (a.open());
    uint16_t v;
    CHECK (a.slave (10).writeRegister (2, uint16_t (55)) == 1);
    CHECK (a.slave (10).readRegisters (2, &v) == 1 && v == 55);
    CHECK (a.slave (11).readRegisters (1, &v) == -1); // it does not exist
    CHECK (a.slave (10).readRegisters (2, &v) == 1 && v == 55);

    // Without its slave, the router goes on
    slave.close();
    CHECK (a.slave (10).readRegisters (2, &v) == -1);
    CHECK (a.slave (10).readRegisters (2, &v) == -1);
    CHECK (!mbpoll2.ended() && slave.open() && slave.run());
    CHECK (a.slave (10).readRegisters (2, &v) == 1 || a.slave (10).readRegisters (2, &v) == 1);

    const Result &r = mbpoll2.stop();
    CHECK (r.code == 0);
    CHECK (contains (r.err, "info: router on 127.0.0.1, port 15145\n"));
    CHECK (contains (r.err, "info: slaves [10,11] on 127.0.0.1, port 15144\n"));
    CHECK (contains (r.err, "error: link lost: 127.0.0.1:15144"));
    CHECK (contains (r.err, "info: link restored: 127.0.0.1:15144\n"));
  }

#ifdef MBPOLL_TEST_RTU
  std::string rtu (const std::string &port, const std::string &rest) {
    return "{\"mode\": \"rtu\", \"connection\": \"" + port + "\", \"settings\": \"115200E1\", " + rest + "}";
  }

  void serial() {
    SerialLine line;
    write (rtu (line.port (0), Slaves));
    Running mbpoll2 ({"-S", File});
    Result r = run ({"-1q", "-a10", "-c3", "-b115200", line.port (1)});
    CHECK (r.code == 0 && r.out == "[1]: \t101\n[2]: \t102\n[3]: \t103\n");

    // Damaged requests: written once, then only counted
    const int fd = ::open (line.port (1).c_str(), O_RDWR | O_NOCTTY);
    CHECK (fd >= 0);
    for (int i = 0; i < 4; i++) {
      CHECK (::write (fd, "\x0A\x03\x00\x00\x00\x01\x12\x34", 8) == 8);
      std::this_thread::sleep_for (std::chrono::milliseconds (150));
    }
    ::close (fd);
    r = run ({"-1q", "-a10", "-b115200", line.port (1)});
    CHECK (r.code == 0 && r.out == "[1]: \t101\n");

    const Result &s = mbpoll2.stop();
    CHECK (count (s.err, "warning: request failed: Invalid CRC") == 2);
    CHECK (contains (s.err, "warning: request failed: Invalid CRC, 3 more times\n"));
    CHECK (s.code == 0 && contains (s.err, "server on " + line.port (0) + ", 115200E1, slaves [10]\n"));
  }

  // The port disappears, as an adapter that is unplugged
  void unplugged() {
    const int fd = posix_openpt (O_RDWR | O_NOCTTY);
    CHECK (fd >= 0 && grantpt (fd) == 0 && unlockpt (fd) == 0);
    const std::string port = ptsname (fd);
    write (rtu (port, Slaves));
    Running mbpoll2 ({"-S", File});
    CHECK (!mbpoll2.ended());
    close (fd);
    for (int i = 0; i < 60 && !mbpoll2.ended(); i++) {
      std::this_thread::sleep_for (std::chrono::milliseconds (50));
    }
    CHECK (mbpoll2.ended());
    const Result &r = mbpoll2.wait();
    CHECK (r.code == 1 && contains (r.err, "mbpoll2: Link lost: " + port + ": "));
    CHECK (contains (r.err, "\"recovery-link\""));
  }
#endif
}

int main() {
  server();
  logFile();
  failures();
  router();
#ifdef MBPOLL_TEST_RTU
  serial();
  unplugged();
#endif
  std::remove (File.c_str());
  return 0;
}
