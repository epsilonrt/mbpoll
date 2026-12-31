// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "check.h"
#include "core/data-type.h"
#include "throws.h"

using namespace mbpoll;
using Format = DataType::Format;
using Registers = std::vector<uint16_t>;

namespace {

  constexpr Modbus::Endian Little = Modbus::EndianBigLittle, Big = Modbus::EndianBigBig;

  // The registers of a text, and this text again from these registers
  bool same (DataType type, const std::string &text, const Registers &expected) {
    Registers registers;
    type.append (registers, text);
    return registers == expected && type.size() == static_cast<int> (expected.size()) &&
           type.toText (registers.data()) == text;
  }

  std::string read (Format format, Registers registers, Modbus::Endian order = Little) {
    const DataType type (format, order);
    CHECK (type.size() == static_cast<int> (registers.size()));
    return type.toText (registers.data());
  }

  bool refuses (Format format, const std::string &text) {
    return refused ([&] {
      Registers registers;
      DataType (format).append (registers, text);
    });
  }
}

int main() {
  // 16 bits
  CHECK (read (Format::Decimal, {1234}) == "1234");
  CHECK (read (Format::Decimal, {0xFFFE}) == "65534 (-2)");
  CHECK (read (Format::Int16, {0xFFFE}) == "-2");
  CHECK (read (Format::Hex, {0xBE}) == "0x00BE");
  CHECK (read (Format::String, {0x4142}) == "AB");
  CHECK (same (DataType (Format::Decimal), "1234", {1234}));
  CHECK (same (DataType (Format::Int16), "-2", {0xFFFE}));
  CHECK (same (DataType (Format::Hex), "0x12AB", {0x12AB}));
  CHECK (refuses (Format::Decimal, "-1") && refuses (Format::Decimal, "65536"));
  CHECK (refuses (Format::Int16, "32768") && refuses (Format::Int16, "-32769"));
  CHECK (refuses (Format::String, "AB"));
  // mbpoll 1 writes 12
  CHECK (refuses (Format::Decimal, "12.5"));

  // 32 bits
  CHECK (same (DataType (Format::Int32), "305419896", {0x5678, 0x1234}));
  CHECK (same (DataType (Format::Int32, Big), "305419896", {0x1234, 0x5678}));
  CHECK (same (DataType (Format::Int32), "-2147483648", {0, 0x8000}));
  CHECK (refuses (Format::Int32, "2147483648"));
  CHECK (same (DataType (Format::Float), "1.5", {0, 0x3FC0}));
  CHECK (same (DataType (Format::Float, Big), "-1.5", {0xBFC0, 0}));
  // As few digits as possible
  CHECK (same (DataType (Format::Float, Big), "0.1", {0x3DCC, 0xCCCD}));
  CHECK (same (DataType (Format::Float, Big), "16777215", {0x4B7F, 0xFFFF}));
  CHECK (read (Format::Float, {0x7F80, 0}, Big) == "inf");
  CHECK (refuses (Format::Float, "1e39") && refuses (Format::Float, "inf"));

  // 64 bits
  CHECK (same (DataType (Format::Int64), "81985529216486895", {0xCDEF, 0x89AB, 0x4567, 0x0123}));
  CHECK (same (DataType (Format::Int64, Big), "81985529216486895", {0x0123, 0x4567, 0x89AB, 0xCDEF}));
  CHECK (same (DataType (Format::Int64), "-9223372036854775808", {0, 0, 0, 0x8000}));
  CHECK (same (DataType (Format::UInt64), "18446744073709551615", {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF}));
  CHECK (same (DataType (Format::UInt64, Big), "18364758544493064720", {0xFEDC, 0xBA98, 0x7654, 0x3210}));
  CHECK (refuses (Format::Int64, "9223372036854775808") && refuses (Format::UInt64, "-1"));
  CHECK (same (DataType (Format::Double, Big), "0.1", {0x3FB9, 0x9999, 0x9999, 0x999A}));
  CHECK (same (DataType (Format::Double), "-2.5", {0, 0, 0, 0xC004}));
  CHECK (same (DataType (Format::Double), "1.7976931348623157e+308", {0xFFFF, 0xFFFF, 0xFFFF, 0x7FEF}));

  // Several values follow each other
  Registers registers;
  DataType (Format::Int32).append (registers, "1");
  DataType (Format::Int32).append (registers, "2");
  CHECK (registers == Registers ({1, 0, 2, 0}));

  CHECK (DataType::parseFormat ("Float") == Format::Float);
  CHECK (DataType::parseFormat ("uint64") == Format::UInt64);
  CHECK (refused ([] { DataType::parseFormat (""); }, "Illegal format"));
  CHECK (refused ([] { DataType::parseFormat ("int8"); }, "Illegal format: int8"));
  CHECK (DataType (Format::Float).description() == "32-bit float (little endian)");
  CHECK (DataType (Format::Int64, Big).description() == "64-bit integer (big endian)");
  CHECK (DataType (Format::Hex, Big).description() == "16-bit register");
  return 0;
}
