// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mbpoll {

  // Order of the registers of a value that takes several of them
  enum class WordOrder {
    LittleEndian, // the first register has the least significant bits
    BigEndian
  };

  // How the registers are displayed, and written from the command line.
  //
  // A register is a number, whatever the processor is: the values are computed, never copied
  // from the memory of the registers.
  class DataType {
    public:
      enum class Format { Decimal, Int16, Hex, String, Int32, Float, Int64, UInt64, Double };

      explicit DataType (Format format = Format::Decimal,
                         WordOrder order = WordOrder::LittleEndian);

      // From the text that follows the colon in -t 4:float. Throws a SyntaxError.
      static Format parseFormat (const std::string &text);

      Format format() const { return m_format; }

      // Number of registers of a value
      int size() const;

      // For the settings, e.g. "32-bit float (little endian)"
      std::string description() const;

      // Displays the value of the first size() registers
      std::string toText (const uint16_t *registers) const;

      // Adds the registers of a value given in the command line. Throws a SyntaxError.
      void append (std::vector<uint16_t> &registers, const std::string &text) const;

    private:
      uint64_t join (const uint16_t *registers) const;
      void split (std::vector<uint16_t> &registers, uint64_t bits) const;

      Format m_format;
      WordOrder m_order;
  };
}
