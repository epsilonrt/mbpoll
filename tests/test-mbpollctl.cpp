// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Each command of mbpollctl, on servers and routers of mbpoll2. MBPOLL_STATE_DIR is set by ctest.
#include "check.h"
#include "core/files.h"
#include "core/registry.h"
#include "mbpoll2/control-server.h"
#include "mbpollctl/mbpollctl.h"
#include "running.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <modbuspp.h>
#include <thread>

using namespace Modbus;

namespace {

  const std::string ServerFile = "test-ctl-server.json", RouterFile = "test-ctl-router.json",
                    Other = "test-ctl-other.json", LogFile = "test-ctl.log";

  Result ctl (const std::vector<std::string> &arguments) {
    std::ostringstream out, err;
    std::vector<const char *> argv {"mbpollctl"};
    for (const std::string &a : arguments) {
      argv.push_back (a.c_str());
    }
    const int code = mbpoll::Mbpollctl (out, err).run (static_cast<int> (argv.size()), argv.data());
    return {code, out.str(), err.str()};
  }

  bool gives (const std::vector<std::string> &arguments, const std::string &out) {
    const Result r = ctl (arguments);
    if (r.code != 0 || r.out != out) {
      std::cerr << r.out << r.err;
    }
    return r.code == 0 && r.out == out;
  }

  bool fails (const std::vector<std::string> &arguments, const std::string &error) {
    const Result r = ctl (arguments);
    return r.code == 1 && r.out.empty() && contains (r.err, error);
  }

  std::string server (const std::string &port, const std::string &values) {
    return "{\"mode\": \"tcp\", \"connection\": \"127.0.0.1\", \"settings\": \"" + port + "\", \"slaves\": "
           "[{\"id\": 10, \"blocks\": [{\"table\": \"holding-register\", \"quantity\": 20, \"values\": [" +
           values + "]}, {\"table\": \"input-register\", \"quantity\": 20}, {\"table\": \"coil\", \"quantity\": 8}, "
           "{\"table\": \"discrete-input\", \"quantity\": 8}]}, {\"id\": 12, \"pdu-adressing\": true, \"blocks\": "
           "[{\"table\": \"holding-register\", \"quantity\": 5, \"values\": [7, 8]}]}]}";
  }

  void write (const std::string &file, const std::string &text) {
    std::ofstream (file) << text;
  }

  uint16_t readAsMaster (const std::string &port, int reference) {
    Master master (Tcp, "127.0.0.1", port);
    uint16_t value;
    master.addSlave (10);
    CHECK (master.open() && master.slave (10).readRegisters (reference, &value) == 1);
    return value;
  }

  void commandLine() {
    for (const std::string command : {"list", "status", "read", "write", "config", "restart", "stop", "log"}) {
      const Result r = ctl ({command, "-h"});
      CHECK (r.code == 0 && contains (r.out, "usage: mbpollctl " + command));
      CHECK (contains (ctl ({"-h"}).out, "\n  " + command + " "));
      if (command != "list") {
        CHECK (fails ({command}, "the number of a server or of a router is missing"));
        CHECK (fails ({command, "x"}, "mbpollctl " + command + ": Illegal number value: x"));
        CHECK (fails ({command, "1", command == "write" ? "1" : "--"},
                      command == "log" ? "no log for the number 1" : "no running server or router"));
      }
    }
    const Result r = ctl ({"list"});
    CHECK (r.code == 0 && r.out.empty() && contains (r.err, "No server nor router is running."));
    CHECK (fails ({"jump"}, "unknown command: jump"));
    CHECK (fails ({"write", "1"}, "no value to write"));
    CHECK (fails ({"read", "1", "2"}, "unexpected argument: 2"));
    CHECK (fails ({"read", "1", "-a", "256"}, "slave address out of range (256)"));
    CHECK (fails ({"read", "1", "-t", "4:float", "-c", "63"}, "62 at most"));
    CHECK (fails ({"config", "1", "name"}, "needs --load"));
  }

  void values() {
    write (ServerFile, server ("15160", "101, 102, 103"));
    Running mbpoll2 ({"-S", ServerFile});

    CHECK (gives ({"read", "1", "-a10", "-c3"}, "[1]: \t101\n[2]: \t102\n[3]: \t103\n"));
    CHECK (gives ({"read", "1", "-a", "10", "-r", "3,1"}, "[3]: \t103\n[1]: \t101\n"));
    CHECK (gives ({"read", "1", "-0", "-a10", "-r0"}, "[0]: \t101\n"));
    // The addresses of the command do not depend on those of the JSON file
    CHECK (gives ({"read", "1", "-a10,12", "-r2"}, "-- Slave 10\n[2]: \t102\n-- Slave 12\n[2]: \t8\n"));

    CHECK (ctl ({"write", "1", "-a10", "-r5", "-t4:float", "1.5", "2.5"}).code == 0);
    CHECK (gives ({"read", "1", "-a10", "-r5", "-t4:float", "-c2"}, "[5]: \t1.5\n[7]: \t2.5\n"));
    CHECK (ctl ({"write", "1", "-a10", "-B", "-t3:int", "--", "-70000"}).code == 0);
    CHECK (gives ({"read", "1", "-a10", "-B", "-t3:int"}, "[1]: \t-70000\n"));
    for (const std::string table : {"0", "1"}) {
      CHECK (ctl ({"write", "1", "-a10", "-r2", "-t", table, "1", "0", "1"}).code == 0);
      CHECK (gives ({"read", "1", "-a10", "-t", table, "-c4"}, "[1]: \t0\n[2]: \t1\n[3]: \t0\n[4]: \t1\n"));
    }
    CHECK (ctl ({"write", "1", "-a10", "-r20", "42"}).code == 0);
    CHECK (readAsMaster ("15160", 20) == 42);

    // All or nothing
    CHECK (fails ({"write", "1", "-a10", "-r20", "1", "2"}, "do not contain all these values"));
    CHECK (readAsMaster ("15160", 20) == 42);
    CHECK (fails ({"read", "1", "-a10", "-r20", "-c2"}, "do not contain all these values"));
    CHECK (fails ({"read", "1", "-a11"}, "number 1: there is no slave 11"));
    CHECK (fails ({"read", "1", "-a12", "-t3"}, "do not contain all these values"));

    const Result &r = mbpoll2.stop();
    CHECK (r.code == 0 && contains (r.err, "info: number 1 for mbpollctl\n"));
  }

  void services() {
    write (ServerFile, server ("15160", "101"));
    write (RouterFile, "{\"mode\": \"tcp\", \"connection\": \"127.0.0.1\", \"settings\": \"15161\", \"masters\": "
           "[{\"name\": \"m\", \"mode\": \"tcp\", \"connection\": \"127.0.0.1\", \"settings\": \"15160\", "
           "\"response-timeout\": 200, \"recovery-link\": true, \"slaves\": [{\"id\": 10}, {\"id\": 11}]}]}");
    std::remove (LogFile.c_str());
    Running a ({"-S", ServerFile}), b ({"-G", RouterFile, "--log-file", LogFile});

    Result r = ctl ({"list"});
    CHECK (r.code == 0 && contains (r.out, "1  server  127.0.0.1, port 15160  slaves [10,12]  "));
    CHECK (contains (r.out, "\n2  router  127.0.0.1, port 15161  slaves [10,11]  ") && contains (r.out, RouterFile));

    // The real slave, which has more than the router knows
    CHECK (gives ({"read", "2", "-a10"}, "[1]: \t101\n"));
    CHECK (ctl ({"write", "2", "-a10", "-r3", "33"}).code == 0);
    CHECK (ctl ({"write", "2", "-a10", "-r4", "44", "55"}).code == 0);
    CHECK (ctl ({"write", "2", "-a10", "-t0", "1"}).code == 0);
    CHECK (ctl ({"write", "2", "-a10", "-t0", "-r3", "1", "1"}).code == 0);
    CHECK (gives ({"read", "1", "-a10", "-r3", "-c3"}, "[3]: \t33\n[4]: \t44\n[5]: \t55\n"));
    CHECK (gives ({"read", "1", "-a10", "-t0", "-c4"}, "[1]: \t1\n[2]: \t0\n[3]: \t1\n[4]: \t1\n"));
    CHECK (fails ({"write", "2", "-a10", "-t3", "1"}, "only the slave itself can write its input registers"));
    CHECK (fails ({"read", "2", "-a10", "-r100"}, "slave 10: Illegal data address"));
    const auto start = std::chrono::steady_clock::now();
    CHECK (fails ({"read", "2", "-a11"}, "slave 11: ")); // it does not exist, in spite of recovery-link
    CHECK (std::chrono::steady_clock::now() - start < std::chrono::seconds (3));

    // The log tells that a slave does not answer a client
    Master master (Tcp, "127.0.0.1", "15161");
    master.addSlave (11);
    master.setResponseTimeout (2);
    uint16_t value;
    CHECK (master.open() && master.slave (11).readRegisters (1, &value) == -1);
    CHECK (master.slave (11).readRegisters (1, &value) == -1);
    r = ctl ({"status", "2"});
    CHECK (r.code == 0 && contains (r.out, "Number....: 2, router\n") && contains (r.out, "Clients...: 1\n"));
    CHECK (contains (r.out, "Requests..: 2, 2 failed\n") && contains (r.out, LogFile));
    CHECK (contains (r.out, "Master....: m, 127.0.0.1, port 15160, slaves [10,11]\n"));
    master.close();
    r = ctl ({"log", "2"});
    CHECK (r.code == 0 && contains (r.out, "warning: request failed: slave 11: "));
    CHECK (fails ({"log", "1"}, "writes its log on its standard error"));

    // log -f ends with the router
    std::thread stop ([] {
      std::this_thread::sleep_for (std::chrono::milliseconds (300));
      CHECK (ctl ({"stop", "2"}).code == 0);
    });
    r = ctl ({"log", "2", "-f"});
    stop.join();
    CHECK (r.code == 0 && contains (r.out, "info: stopped\n"));
    CHECK (b.wait().code == 0 && !a.ended());
    CHECK (ctl ({"stop", "1"}).code == 0 && a.wait().code == 0);
    CHECK (fails ({"stop", "1"}, "no running server or router"));
  }

  void configuration() {
    write (ServerFile, server ("15160", "101"));
    write (Other, "{\"x\": " + server ("15162", "201") + ", \"y\": " + server ("15163", "301") + "}");
    Running mbpoll2 ({"-S", ServerFile});

    // restart: the file again
    CHECK (ctl ({"write", "1", "-a10", "55"}).code == 0);
    CHECK (ctl ({"restart", "1"}).code == 0);
    CHECK (gives ({"read", "1", "-a10"}, "[1]: \t101\n") && readAsMaster ("15160", 1) == 101);

    CHECK (fails ({"config", "1", "--load", Other}, "the name of an object is needed, among: x, y"));
    CHECK (ctl ({"config", "1", "--load", Other, "y"}).code == 0);
    CHECK (readAsMaster ("15163", 1) == 301);
    CHECK (contains (ctl ({"config", "1"}).out, "\"settings\": \"15163\""));
    Result r = ctl ({"config", "1", "--set", "settings=15162", "--set", "quantty=1"});
    CHECK (r.code == 0 && contains (r.err, "warning: unknown key \"quantty\""));
    CHECK (readAsMaster ("15162", 1) == 301);

    // Refused: the previous configuration and its values are still there
    CHECK (ctl ({"write", "1", "-a10", "56"}).code == 0);
    CHECK (fails ({"config", "1", "--set", "mode=ascii"}, "number 1: "));
    CHECK (fails ({"config", "1", "--load", "no-such-file"}, "Cannot open no-such-file"));
    Server busy (Tcp, "127.0.0.1", "15164");
    busy.addSlave (1);
    CHECK (busy.open());
    Master client (Tcp, "127.0.0.1", "15162");
    client.addSlave (10);
    uint16_t value;
    CHECK (client.open() && client.slave (10).readRegisters (1, &value) == 1);
    CHECK (contains (ctl ({"status", "1"}).out, "Clients...: 1\n"));
    CHECK (fails ({"config", "1", "--set", "settings=15164"}, "The previous configuration is used again"));
    CHECK (client.slave (10).readRegisters (1, &value) == -1);
    client.close();
    CHECK (contains (ctl ({"status", "1"}).out, "Clients...: 0\n"));
    CHECK (readAsMaster ("15162", 1) == 56);

    // Without --save, restart forgets it. With --save, it does not.
    CHECK (ctl ({"restart", "1"}).code == 0 && readAsMaster ("15160", 1) == 101);
    CHECK (ctl ({"config", "1", "--set", "settings=15162", "--save"}).code == 0);
    CHECK (ctl ({"restart", "1"}).code == 0 && readAsMaster ("15162", 1) == 101);
    CHECK (std::ifstream (ServerFile + ".bak").is_open());

    // The file is wrong: the server goes on
    write (ServerFile, "{");
    CHECK (fails ({"restart", "1"}, "number 1: "));
    CHECK (readAsMaster ("15162", 1) == 101);
    r = mbpoll2.stop();
    CHECK (r.code == 0);
  }

  // If its socket cannot be created, the Modbus clients are still served
  void withoutControl() {
    const std::string socket = mbpoll::Registry().socketPath (1);
    write (ServerFile, server ("15160", "101"));
    mbpoll::makePrivateDirectory (socket);
    write (socket + "/file", "");
    Running mbpoll2 ({"-S", ServerFile});
    CHECK (!mbpoll2.ended() && readAsMaster ("15160", 1) == 101);
    const Result &r = mbpoll2.stop();
    CHECK (r.code == 0 && contains (r.err, "warning: mbpollctl cannot be used: Socket "));
    std::remove ((socket + "/file").c_str());
  }

  // The socket is closed, but the program has not ended: the disk is busy, for example
  void slowEnd() {
    const mbpoll::Registry registry;
    std::atomic<bool> isReady (false), isAsked (false);
    std::thread server ([&] {
      const mbpoll::Registry::Number number = registry.take();
      {
        mbpoll::ControlServer control (registry.socketPath (1), [&] (const nlohmann::json &) {
          isAsked = true;
          return nlohmann::json::object();
        });
        isReady = true;
        for (int i = 0; i < 1000 && !isAsked; i++) {
          control.poll();
          std::this_thread::sleep_for (std::chrono::milliseconds (10));
        }
        control.poll();
      }
      std::this_thread::sleep_for (std::chrono::seconds (6));
    });
    while (!isReady) {
      std::this_thread::sleep_for (std::chrono::milliseconds (5));
    }
    std::thread other ([&] {
      std::this_thread::sleep_for (std::chrono::seconds (2));
      const Result list = ctl ({"list"});
      CHECK (contains (list.err, "it may be starting or stopping"));
    });
    const Result stop = ctl ({"stop", "1"});
    other.join();
    server.join();
    CHECK (stop.code == 0 && stop.err.empty());
  }
}

int main() {
  commandLine();
  values();
  services();
  configuration();
  slowEnd();
  withoutControl();
  for (const std::string &file : {ServerFile, ServerFile + ".bak", RouterFile, Other, LogFile}) {
    std::remove (file.c_str());
  }
  return 0;
}
