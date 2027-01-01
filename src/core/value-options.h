// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/values.h"

#include <memory>
#include <popl.hpp>
#include <string>
#include <vector>

namespace mbpoll {

  // The options that choose the values to read or to write, the same ones for a master and for
  // mbpollctl: -a, -r, -c, -t, -B and -0
  class ValueOptions {
    public:
      void addTo (popl::OptionParser &parser, const char *slaveHelp);

      std::vector<std::shared_ptr<popl::Option>> all() const;

      // What the options choose, once they are parsed. "texts" are the values to write, none to
      // read. The range of the slaves, which depends on the link, is left to the caller.
      // Throws a SyntaxError.
      Values values (const std::vector<std::string> &texts) const;

    private:
      using Text = std::shared_ptr<popl::Value<std::string>>;
      using Switch = std::shared_ptr<popl::Switch>;

      void setType (Values &v) const;
      void setData (Values &v, const std::vector<std::string> &texts) const;
      void checkCount (const Values &v) const;

      Text m_slaves, m_references, m_count, m_type;
      Switch m_bigEndian, m_pdu;
  };

  // The last value if an option is repeated, as in mbpoll 1
  template <class Option>
  std::string lastValue (const Option &option) {
    return option->value (option->count() - 1);
  }

  // Throws a SyntaxError
  void checkRange (const std::string &name, const std::vector<int> &list, int min, int max);
}
