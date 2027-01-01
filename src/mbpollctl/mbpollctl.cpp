// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpollctl/mbpollctl.h"
#include "mbpollctl/service-commands.h"
#include "mbpollctl/value-commands.h"

#include <functional>
#include <memory>

namespace mbpoll {

  namespace {

    struct Entry {
      const char *name;
      std::function<std::unique_ptr<Program> (std::ostream &out, std::ostream &err)> make;
    };

    template <class T>
    std::unique_ptr<Program> make (std::ostream &out, std::ostream &err) {
      return std::make_unique<T> (out, err);
    }

    const Entry Commands[] = {
      {"list", make<ListCommand>}, {"status", make<StatusCommand>}, {"read", make<ReadCommand>},
      {"write", make<WriteCommand>}, {"config", make<ConfigCommand>}, {"restart", make<RestartCommand>},
      {"stop", make<StopCommand>}, {"log", make<LogCommand>}
    };
  }

  Mbpollctl::Mbpollctl (std::ostream &out, std::ostream &err)
    : Program ("mbpollctl", "command [arguments...]",
               "Controls the running servers and routers of mbpoll2, those of the same user.\n\n"
               "  list       list them, with their numbers\n"
               "  status     display the state of one of them\n"
               "  read       read the values of a slave\n"
               "  write      write values in a slave\n"
               "  config     display or change the configuration\n"
               "  restart    read the JSON file again\n"
               "  stop       stop a server or a router\n"
               "  log        display the log\n\n"
               "mbpollctl command -h describes a command. For example:\n"
               "  mbpollctl read 1 -a 10 -t 4:float -r 1 -c 4", out, err) {}

  int Mbpollctl::run (int argc, const char *const argv[]) {
    if (argc > 1) {
      for (const Entry &command : Commands) {
        if (argv[1] == std::string (command.name)) {
          return command.make (out(), err())->run (argc - 1, argv + 1);
        }
      }
    }
    return Program::run (argc, argv);
  }

  int Mbpollctl::execute (const std::vector<std::string> &arguments) {
    if (arguments.empty()) {
      throw SyntaxError ("command missing");
    }
    throw SyntaxError ("unknown command: " + arguments.front());
  }
}
