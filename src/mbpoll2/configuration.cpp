// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/configuration.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace mbpoll {

  using nlohmann::json;

  namespace {

    std::string read (const std::string &file) {
      std::ostringstream text;
      errno = 0;
      const std::ifstream stream (file);

      if (!stream) {
        throw std::runtime_error ("Cannot open " + file + ": " + std::strerror (errno));
      }
      text << stream.rdbuf();
      return text.str();
    }

    void write (const std::string &file, const std::string &text) {
      errno = 0;
      std::ofstream stream (file);

      if (! (stream << text << std::flush)) {
        throw std::runtime_error ("Cannot write " + file + ": " + std::strerror (errno));
      }
    }

    // The one that libmodbuspp uses
    json &find (json &document, const std::string &name) {
      if (!name.empty() && document.contains (name)) {
        return document[name];
      }
      if (!document.contains ("mode")) {
        for (json &object : document) {
          if (object.is_object() && object.contains ("mode")) {
            return object;
          }
        }
      }
      return document;
    }
  }

  Configuration::Configuration (const std::string &text, const std::string &name) {
    json document = json::parse (text);
    m_object = find (document, name);
  }

  Configuration Configuration::fromFile (const std::string &file, const std::string &name) {
    return Configuration (read (file), name);
  }

  void Configuration::set (const std::string &assignment) {
    const size_t equal = assignment.find ('=');

    if (equal == 0 || equal == std::string::npos) {
      throw std::invalid_argument ("key=value is expected: " + assignment);
    }
    const std::string key = assignment.substr (0, equal), text = assignment.substr (equal + 1);
    std::string path = "/" + key;
    std::replace (path.begin(), path.end(), '.', '/');
    const json::json_pointer pointer (path);

    try {
      m_object.at (pointer.parent_pointer()); // it must exist, otherwise arrays would be filled
    }
    catch (const json::exception &) {
      throw std::invalid_argument ("there is no \"" + key.substr (0, key.rfind ('.')) +
                                   "\" in the configuration");
    }
    json &item = m_object[pointer];
    json value = json::parse (text, nullptr, false);
    // "settings": "1502" is a text, as all the words without quotes
    item = value.is_discarded() || (item.is_string() && !value.is_string()) ? json (text) : value;
  }

  void Configuration::save (const std::string &file, const std::string &name) const {
    const std::string previous = read (file);
    json document = json::parse (previous);

    find (document, name) = m_object;
    write (file + ".bak", previous);
    write (file, document.dump (2) + "\n");
  }
}
