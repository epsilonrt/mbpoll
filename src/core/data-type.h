// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <modbuspp/data.h>

namespace mbpoll {

  // How the registers are displayed, and written from the command line.
  //
  // Only the choice of the type and its text are here: Modbus::Data converts the registers.
  class DataType {
    public:
      enum class Format { Decimal, Int16, Hex, String, Int32, Float, Int64, UInt64, Double };

      // By default, the first register of a value has its least significant bits
      explicit DataType (Format format = Format::Decimal,
                         Modbus::Endian endian = Modbus::EndianBigLittle);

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
      template <class T> T value (const uint16_t *registers) const;
      template <class T> void add (std::vector<uint16_t> &registers, T value) const;

      Format m_format;
      Modbus::Endian m_endian;
  };
}
