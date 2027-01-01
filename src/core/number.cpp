// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/number.h"
#include "core/syntax-error.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace mbpoll {

  namespace {

    // The largest useful list: all the references
    constexpr size_t MaxListSize = 65536;

    [[noreturn]] void illegalValue (const std::string &name, const std::string &text) {
      throw SyntaxError ("Illegal " + name + " value: " + text);
    }

    [[noreturn]] void outOfRange (const std::string &name, const std::string &text) {
      throw SyntaxError (name + " out of range (" + text + ")");
    }

    template <class T>
    std::string display (T value) {
      std::ostringstream s;
      s << value;
      return s.str();
    }
  }

  int64_t parseInteger (const std::string &name, const std::string &text, int64_t min, int64_t max,
                        int base) {
    char *end;
    errno = 0;
    const long long value = std::strtoll (text.c_str(), &end, base);
    if (end == text.c_str() || *end != '\0') {
      illegalValue (name, text);
    }
    if (errno == ERANGE || value < min || value > max) {
      outOfRange (name, text);
    }
    return value;
  }

  uint64_t parseUnsigned (const std::string &name, const std::string &text, int base) {
    char *end;
    errno = 0;
    const unsigned long long value = std::strtoull (text.c_str(), &end, base);
    if (end == text.c_str() || *end != '\0') {
      illegalValue (name, text);
    }
    // strtoull() accepts -1, and returns the largest number
    if (errno == ERANGE || text.find ('-') != std::string::npos) {
      outOfRange (name, text);
    }
    return value;
  }

  double parseReal (const std::string &name, const std::string &text, double min, double max) {
    char *end;
    errno = 0;
    const double value = std::strtod (text.c_str(), &end);
    if (end == text.c_str() || *end != '\0') {
      illegalValue (name, text);
    }
    if (errno == ERANGE || !std::isfinite (value) || value < min || value > max) {
      outOfRange (name, text);
    }
    return value;
  }

  std::vector<int> parseNumberList (const std::string &name, const std::string &text) {
    std::vector<int> list;
    std::istringstream items (text);
    std::string item;

    // A comma at the end is accepted, as in mbpoll 1
    while (std::getline (items, item, ',')) {
      const auto number = [&name] (const std::string &t) {
        return static_cast<int> (parseInteger (name, t, INT_MIN, INT_MAX));
      };
      const size_t colon = item.find (':');
      int64_t first = number (item.substr (0, colon));
      int64_t last = first;

      if (colon != std::string::npos) {
        last = number (item.substr (colon + 1));
        if (last < first) {
          std::swap (first, last);
        }
      }
      if (static_cast<uint64_t> (last - first) >= MaxListSize - list.size()) {
        throw SyntaxError ("Too many values in the " + name + " list: " + text);
      }
      for (int64_t i = first; i <= last; i++) {
        list.push_back (static_cast<int> (i));
      }
    }
    if (list.empty()) {
      illegalValue (name, text);
    }
    return list;
  }

  std::string lowerCase (std::string text) {
    std::transform (text.begin(), text.end(), text.begin(),
                    [] (unsigned char c) { return static_cast<char> (std::tolower (c)); });
    return text;
  }

  int parseChoice (const std::string &name, const std::string &text,
                   const std::vector<std::string> &words) {
    const auto it = std::find (words.begin(), words.end(), lowerCase (text));
    if (it == words.end()) {
      throw SyntaxError ("Illegal " + name + ": " + text);
    }
    return static_cast<int> (it - words.begin());
  }

  std::string toText (const std::vector<int> &list) {
    std::string text;
    for (const int i : list) {
      text += (text.empty() ? "" : ",") + display (i);
    }
    return "[" + text + "]";
  }
}
