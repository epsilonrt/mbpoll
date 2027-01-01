// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/value-options.h"
#include "core/number.h"
#include "core/syntax-error.h"

#include <climits>

namespace mbpoll {

  namespace {

    constexpr int MaxReference = 65536;
    constexpr int MaxRegisters = 125; // in a request
  }

  void checkRange (const std::string &name, const std::vector<int> &list, int min, int max) {
    for (const int i : list) {
      if (i < min || i > max) {
        throw SyntaxError (name + " out of range (" + std::to_string (i) + ")");
      }
    }
  }

  void ValueOptions::addTo (popl::OptionParser &parser, const char *slaveHelp) {
    const auto text = [&parser] (const char *s, const char *l, const char *help, const char *def) {
      return parser.add<popl::Value<std::string>> (s, l, help, def);
    };

    m_slaves = text ("a", "slave", slaveHelp, "1");
    m_references = text ("r", "reference", "start reference; for reading, a list: 1,5,10:20.\n"
                         "The first one is 1: -r 10 is the address 9 of the Modbus\n"
                         "protocol. If the manual of your device starts at 0, add -0", "1");
    m_count = text ("c", "count", "number of values to read, 1-125, 62 at most for 32-bit\n"
                    "values and 31 for 64-bit values", "1");
    m_type = text ("t", "type", "type of data:\n"
                   "0  discrete output (coil)\n"
                   "1  discrete input\n"
                   "3  input register, 16 bits\n"
                   "4  output (holding) register, 16 bits\n"
                   "with the display of the registers, e.g. 4:float\n"
                   ":int16 :hex :string           16 bits\n"
                   ":int :float                   32 bits\n"
                   ":int64 :uint64 :double        64 bits", "4");
    m_bigEndian = parser.add<popl::Switch> ("B", "big-endian", "32 and 64-bit values: the first "
                                            "register has the most\nsignificant bits");
    m_pdu = parser.add<popl::Switch> ("0", "pdu",
                                      "the first reference is 0 (PDU addressing) instead of 1");
  }

  std::vector<std::shared_ptr<popl::Option>> ValueOptions::all() const {
    return {m_slaves, m_references, m_count, m_type, m_bigEndian, m_pdu};
  }

  Values ValueOptions::values (const std::vector<std::string> &texts) const {
    Values v;

    setType (v);
    if (m_slaves->is_set()) {
      v.slaves = parseNumberList ("slave address", lastValue (m_slaves));
    }
    if (m_references->is_set()) {
      v.references = parseNumberList ("start reference", lastValue (m_references));
    }
    if (m_count->is_set()) {
      v.count = static_cast<int> (parseInteger ("number of values", lastValue (m_count), 1,
                                  MaxRegisters));
    }
    v.pduAddressing = m_pdu->is_set();
    if (texts.empty()) {
      checkCount (v);
    }
    else {
      setData (v, texts);
    }
    const int first = v.pduAddressing ? 0 : 1;
    checkRange ("start reference", v.references, first, MaxReference - 1 + first);
    return v;
  }

  void ValueOptions::setType (Values &v) const {
    const std::string text = lastValue (m_type);
    const size_t colon = text.find (':');
    const int64_t table = parseInteger ("function", text.substr (0, colon), INT_MIN, INT_MAX);

    if (table != 0 && table != 1 && table != 3 && table != 4) {
      throw SyntaxError ("Illegal function: " + std::to_string (table));
    }
    v.table = static_cast<Table> (table);
    v.type = DataType (colon == std::string::npos ? DataType::Format::Decimal
                       : DataType::parseFormat (text.substr (colon + 1)),
                       m_bigEndian->is_set() ? Modbus::EndianBigBig : Modbus::EndianBigLittle);
  }

  void ValueOptions::setData (Values &v, const std::vector<std::string> &texts) const {
    if (m_count->is_set()) {
      throw SyntaxError ("-c parameter must not be specified for writing");
    }
    for (const std::string &text : texts) {
      if (isBits (v.table)) {
        v.bits.push_back (parseInteger ("data", text, 0, 1, 10) != 0);
      }
      else {
        v.type.append (v.registers, text);
      }
    }
    v.count = static_cast<int> (texts.size());
    if (v.slaves.size() > 1) {
      throw SyntaxError ("You can give a slave address list only for reading");
    }
    if (v.references.size() > 1) {
      throw SyntaxError ("You can give a start ref list only for reading");
    }
  }

  void ValueOptions::checkCount (const Values &v) const {
    if (v.count > 1 && v.references.size() > 1) {
      throw SyntaxError ("-c parameter must not be specified with a list of references");
    }
    const int max = MaxRegisters / v.valueSize();
    if (v.count > max) {
      throw SyntaxError ("number of values out of range (" + std::to_string (v.count) + "), " +
                         std::to_string (max) + " at most for " +
                         std::to_string (16 * v.valueSize()) + "-bit values");
    }
  }
}
