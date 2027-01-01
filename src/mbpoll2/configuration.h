// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace mbpoll {

  // The JSON object that describes a server or a router. libmodbuspp checks it: this class only
  // changes it and saves it. Everything throws a std::exception.
  class Configuration {
    public:
      Configuration() = default;

      // Without any name, the only object of the text
      Configuration (const std::string &text, const std::string &name);
      static Configuration fromFile (const std::string &file, const std::string &name);

      std::string text() const { return m_object.dump (2); }

      // e.g. "response-timeout=1000", "rtu.rts=down" or "masters.0.settings=9600E1"
      void set (const std::string &assignment);

      // Replaces the object of this name in the file. Keeps the previous file, with the
      // extension .bak.
      void save (const std::string &file, const std::string &name) const;

    private:
      nlohmann::json m_object;
  };
}
