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

    // A value received in registers
    template <class T>
    class Received : public Modbus::Data<T> {
      public:
        Received (const uint16_t *registers, Modbus::Endian endian) {
          this->setEndianness (endian);
          std::copy_n (registers, this->registers().size(), this->registers().begin());
          this->updateValue();
        }
    };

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

  DataType::DataType (Format format, Modbus::Endian endian)
    : m_format (format), m_endian (endian) {}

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
    return text + (m_endian == Modbus::EndianBigBig ? " (big endian)" : " (little endian)");
  }

  template <class T>
  T DataType::value (const uint16_t *registers) const {
    return Received<T> (registers, m_endian).value();
  }

  template <class T>
  void DataType::add (std::vector<uint16_t> &registers, T value) const {
    Modbus::Data<T> data (value);
    data.setEndianness (m_endian);
    registers.insert (registers.end(), data.registers().begin(), data.registers().end());
  }

  std::string DataType::toText (const uint16_t *registers) const {
    const uint16_t word = registers[0];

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
        return print ("%" PRId32, value<int32_t> (registers));
      case Format::Float:
        return shortest<float> (value<float> (registers), 6, 9, std::strtof);
      case Format::Int64:
        return print ("%" PRId64, value<int64_t> (registers));
      case Format::UInt64:
        return print ("%" PRIu64, value<uint64_t> (registers));
      case Format::Double:
        return shortest<double> (value<double> (registers), 15, 17, std::strtod);
    }
    return {};
  }

  void DataType::append (std::vector<uint16_t> &registers, const std::string &text) const {
    switch (m_format) {
      case Format::Decimal:
      case Format::Hex:
        add (registers, static_cast<uint16_t> (parseInteger (DataName, text, 0, UINT16_MAX)));
        break;
      case Format::Int16:
        add (registers, static_cast<int16_t> (parseInteger (DataName, text, INT16_MIN, INT16_MAX)));
        break;
      case Format::String:
        throw SyntaxError ("You can use string format only for output");
      case Format::Int32:
        add (registers,
             static_cast<int32_t> (parseInteger (DataName, text, INT32_MIN, INT32_MAX, 10)));
        break;
      case Format::Float:
        add (registers, static_cast<float> (parseReal (DataName, text, -FLT_MAX, FLT_MAX)));
        break;
      case Format::Int64:
        add (registers,
             static_cast<int64_t> (parseInteger (DataName, text, INT64_MIN, INT64_MAX, 10)));
        break;
      case Format::UInt64:
        add (registers, static_cast<uint64_t> (parseUnsigned (DataName, text, 10)));
        break;
      case Format::Double:
        add (registers, parseReal (DataName, text, -DBL_MAX, DBL_MAX));
        break;
    }
  }
}
