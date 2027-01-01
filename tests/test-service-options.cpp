// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "check.h"
#include "mbpoll2/master-options.h"
#include "mbpoll2/service-options.h"
#include "throws.h"

using namespace mbpoll;

static ServiceSettings parse (std::vector<const char *> arguments) {
  popl::OptionParser parser;
  MasterOptions master;
  ServiceOptions service;

  arguments.insert (arguments.begin(), "mbpoll2");
  parser.set_strict();
  master.addTo (parser);
  service.addTo (parser);
  parser.parse (static_cast<int> (arguments.size()), arguments.data());
  if (!service.isSet()) {
    service.checkUnused();
    return {};
  }
  return service.settings (parser.non_option_args(), master);
}

static bool refuses (const std::vector<const char *> &arguments, const std::string &text) {
  return refused ([&] { parse (arguments); }, text);
}

int main() {
  ServiceSettings s = parse ({"-S", "a.json", "-f"});
  CHECK (!s.isRouter && s.file == "a.json" && s.key.empty() && s.logFile.empty());
  CHECK (s.logLevel == LogLevel::Info && s.isForeground && !parse ({"-S", "a.json"}).isForeground);
  s = parse ({"-f", "-G", "b.json", "main", "--log-file", "x.log", "--log-level", "WARNING"});
  CHECK (s.isRouter && s.file == "b.json" && s.key == "main" && s.logFile == "x.log");
  CHECK (s.logLevel == LogLevel::Warning);
  CHECK (parse ({"--server=a.json", "--foreground", "--log-level=error"}).logLevel == LogLevel::Error);
  CHECK (parse ({"-S", "a.json", "-fv"}).logLevel == LogLevel::Debug);
  CHECK (parse ({"-S", "a.json", "-fq"}).logLevel == LogLevel::Warning);
  CHECK (parse ({"host"}).file.empty());

  CHECK (refuses ({"-S", "a", "-G", "b", "-f"}, "together"));
  CHECK (refuses ({"-S", "a", "-S", "b", "-f"}, "once"));
  CHECK (refuses ({"-S", "a", "-f", "x", "y"}, "only one name"));
  CHECK (refuses ({"-S", "a", "-f", "--log-level", "all"}, "Illegal log level: all"));
  CHECK (refuses ({"-S", "a", "-fqv"}, "together"));
  CHECK (refuses ({"-S", "a", "-fq", "--log-level", "info"}, "together"));
  CHECK (refuses ({"-f", "host"}, "--foreground needs -S or -G"));
  CHECK (refuses ({"--log-file", "x", "host"}, "--log-file needs"));
  CHECK (refuses ({"--log-level", "info", "host"}, "--log-level needs"));

  // All the options of the master are refused, and named
  for (const char *option : {"-mrtu", "-a1", "-r1", "-c1", "-t4", "-B", "-u", "-0", "-W", "-1", "-N1",
                             "-l1000", "-o1", "-x", "-Q", "-X", "-p502", "-b9600", "-d8", "-s1",
                             "-Peven"}) {
    CHECK (refuses ({"-S", "a", "-f", option}, std::string (option, 2) + " cannot be used with -S: "
                    "the settings are in the JSON file"));
  }
  CHECK (refuses ({"-S", "a", "-f", "-R7"}, "-R cannot be used with -S: give the keys \"rts\""));
  CHECK (refuses ({"-G", "a", "-f", "-F"}, "-F cannot be used with -G: give the keys \"rts\""));
  return 0;
}
