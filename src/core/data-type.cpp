// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/data-type.h"
#include "core/number.h"
#include "core/syntax-error.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace mbpoll {

  namespace {

    const char DataName[] = "data";

    struct Name {
      const char *text;
      DataType::Format format;
    };

    const Name Names[] = {
      {"int16", DataType::Format::Int16},
      {"hex", DataType::Format::Hex},
      {"string", DataType::Format::String},
      {"int", DataType::Format::Int32},
      {"float", DataType::Format::Float},
      {"int64", DataType::Format::Int64},
      {"uint64", DataType::Format::UInt64},
      {"double", DataType::Format::Double},
    };

    // The same bits, in another type
    template <class To, class From>
    To bitCast (From from) {
      static_assert (sizeof (To) == sizeof (From), "different sizes");
      To to;
      std::memcpy (&to, &from, sizeof (to));
      return to;
    }

    template <class... Args>
    std::string print (const char *format, Args... args) {
      char buffer[40];
      std::snprintf (buffer, sizeof (buffer), format, args...);
      return buffer;
    }

    // The shortest text that gives the same number: "min" digits are often enough, "max" are always
    template <class T>
    std::string shortest (T value, int min, int max, T (*parse) (const char *, char **)) {
      std::string text;
      for (int digits = min; digits <= max; digits++) {
        text = print ("%.*g", digits, static_cast<double> (value));
        if (parse (text.c_str(), nullptr) == value) {
          break;
        }
      }
      return text;
    }
  }

  DataType::DataType (Format format, WordOrder order) : m_format (format), m_order (order) {}

  DataType::Format DataType::parseFormat (const std::string &text) {
    std::string lower (text);
    std::transform (lower.begin(), lower.end(), lower.begin(),
                    [] (unsigned char c) { return static_cast<char> (std::tolower (c)); });
    for (const Name &name : Names) {
      if (lower == name.text) {
        return name.format;
      }
    }
    throw SyntaxError ("Illegal format: " + text);
  }

  int DataType::size() const {
    switch (m_format) {
      case Format::Int32:
      case Format::Float:
        return 2;
      case Format::Int64:
      case Format::UInt64:
      case Format::Double:
        return 4;
      default:
        return 1;
    }
  }

  std::string DataType::description() const {
    std::string text;
    switch (m_format) {
      case Format::Int32:
        text = "32-bit integer";
        break;
      case Format::Float:
        text = "32-bit float";
        break;
      case Format::Int64:
        text = "64-bit integer";
        break;
      case Format::UInt64:
        text = "64-bit unsigned integer";
        break;
      case Format::Double:
        text = "64-bit float";
        break;
      default:
        return "16-bit register";
    }
    return text + (m_order == WordOrder::BigEndian ? " (big endian)" : " (little endian)");
  }

  uint64_t DataType::join (const uint16_t *registers) const {
    const int n = size();
    uint64_t bits = 0;
    for (int i = 0; i < n; i++) {
      // from the most significant one
      bits = (bits << 16) | registers[m_order == WordOrder::BigEndian ? i : n - 1 - i];
    }
    return bits;
  }

  void DataType::split (std::vector<uint16_t> &registers, uint64_t bits) const {
    const int n = size();
    for (int i = 0; i < n; i++) {
      const int shift = 16 * (m_order == WordOrder::BigEndian ? n - 1 - i : i);
      registers.push_back (static_cast<uint16_t> (bits >> shift));
    }
  }

  std::string DataType::toText (const uint16_t *registers) const {
    const uint64_t bits = join (registers);
    const auto word = static_cast<uint16_t> (bits);

    switch (m_format) {
      case Format::Decimal:
        if (word & 0x8000) {
          return print ("%u (%d)", static_cast<unsigned> (word),
                        static_cast<int> (static_cast<int16_t> (word)));
        }
        return print ("%u", static_cast<unsigned> (word));
      case Format::Int16:
        return print ("%d", static_cast<int> (static_cast<int16_t> (word)));
      case Format::Hex:
        return print ("0x%04X", static_cast<unsigned> (word));
      case Format::String:
        return {static_cast<char> (word >> 8), static_cast<char> (word & 0xFF)};
      case Format::Int32:
        return print ("%" PRId32, static_cast<int32_t> (static_cast<uint32_t> (bits)));
      case Format::Float:
        return shortest<float> (bitCast<float> (static_cast<uint32_t> (bits)), 6, 9, std::strtof);
      case Format::Int64:
        return print ("%" PRId64, static_cast<int64_t> (bits));
      case Format::UInt64:
        return print ("%" PRIu64, bits);
      case Format::Double:
        return shortest<double> (bitCast<double> (bits), 15, 17, std::strtod);
    }
    return {};
  }

  void DataType::append (std::vector<uint16_t> &registers, const std::string &text) const {
    uint64_t bits = 0;

    switch (m_format) {
      case Format::Decimal:
      case Format::Hex:
        bits = static_cast<uint64_t> (parseInteger (DataName, text, 0, UINT16_MAX));
        break;
      case Format::Int16:
        bits = static_cast<uint64_t> (parseInteger (DataName, text, INT16_MIN, INT16_MAX));
        break;
      case Format::String:
        throw SyntaxError ("You can use string format only for output");
      case Format::Int32:
        bits = static_cast<uint64_t> (parseInteger (DataName, text, INT32_MIN, INT32_MAX, 10));
        break;
      case Format::Float:
        bits = bitCast<uint32_t> (static_cast<float> (parseReal (DataName, text, -FLT_MAX, FLT_MAX)));
        break;
      case Format::Int64:
        bits = static_cast<uint64_t> (parseInteger (DataName, text, INT64_MIN, INT64_MAX, 10));
        break;
      case Format::UInt64:
        bits = parseUnsigned (DataName, text, 10);
        break;
      case Format::Double:
        bits = bitCast<uint64_t> (parseReal (DataName, text, -DBL_MAX, DBL_MAX));
        break;
    }
    split (registers, bits);
  }
}
