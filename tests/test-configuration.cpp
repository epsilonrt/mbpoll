// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "check.h"
#include "mbpoll2/configuration.h"

#include <cstdio>
#include <fstream>
#include <sstream>

using namespace mbpoll;
using nlohmann::json;

namespace {

  const std::string File = "test-configuration.json";

  json object (const Configuration &configuration) {
    return json::parse (configuration.text());
  }

  bool refuses (Configuration &configuration, const std::string &assignment) {
    const std::string before = configuration.text();
    try {
      configuration.set (assignment);
    }
    catch (const std::exception &) {
      return configuration.text() == before;
    }
    return false;
  }

  json content (const std::string &file) {
    std::ostringstream text;
    text << std::ifstream (file).rdbuf();
    return json::parse (text.str());
  }
}

int main() {
  const std::string two = "{\"_comment\": \"x\", \"a\": {\"mode\": \"tcp\", \"settings\": \"1\"}, "
                          "\"b\": {\"mode\": \"rtu\", \"settings\": \"2\"}}";
  CHECK (object (Configuration (two, "b")).at ("settings") == "2");
  CHECK (object (Configuration ("{\"only\": {\"mode\": \"tcp\"}}", "")).size() == 1);

  Configuration c ("{\"mode\": \"tcp\", \"settings\": \"1502\", \"response-timeout\": 500, "
                   "\"masters\": [{\"name\": \"m\", \"settings\": \"9600E1\"}], \"rtu\": {}}", "");
  c.set ("settings=1503"); // still a text
  c.set ("response-timeout=1000");
  c.set ("recovery-link=true");
  c.set ("masters.0.settings=19200E1");
  c.set ("rtu.rts=down");
  c.set ("connection=a=b");
  const json o = object (c);
  CHECK (o.at ("settings") == "1503" && o.at ("response-timeout") == 1000 && o.at ("recovery-link") == true);
  CHECK (o.at ("masters")[0] == json ({{"name", "m"}, {"settings", "19200E1"}}));
  CHECK (o.at ("rtu") == json ({{"rts", "down"}}) && o.at ("connection") == "a=b");
  CHECK (refuses (c, "settings") && refuses (c, "=1") && refuses (c, "no.such=1"));
  CHECK (refuses (c, "masters.5.settings=1") && refuses (c, "masters.x=1"));

  // Only its own object is replaced, and the previous file is kept
  std::ofstream (File) << two;
  Configuration b = Configuration::fromFile (File, "b");
  b.set ("settings=3");
  b.save (File, "b");
  CHECK (content (File).at ("b").at ("settings") == "3");
  CHECK (content (File).at ("a").at ("settings") == "1" && content (File).at ("_comment") == "x");
  CHECK (content (File + ".bak") == json::parse (two));
  std::remove (File.c_str());
  std::remove ((File + ".bak").c_str());
  return 0;
}
