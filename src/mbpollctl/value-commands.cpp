// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpollctl/value-commands.h"
#include "core/control-protocol.h"
#include "mbpollctl/control-client.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <ostream>

namespace mbpoll {

  using nlohmann::json;

  namespace {

    const char SlaveHelp[] = "slave address, 0-255. For reading, a list: 32,33,36:40";

    json target (const Values &values, int slave, int reference) {
      return {{"slave", slave}, {"table", protocolName (values.table)},
        {"address", reference - (values.pduAddressing ? 0 : 1)}};
    }

    Values parse (const ValueOptions &options, const std::vector<std::string> &texts) {
      const Values values = options.values (texts);
      checkRange ("slave address", values.slaves, 0, 255);
      return values;
    }
  }

  ReadCommand::ReadCommand (std::ostream &out, std::ostream &err)
    : Command ("read", "[options]", "Reads the values of a slave of a server, or of a slave behind a router.",
               out, err) {}

  void ReadCommand::addOptions (popl::OptionParser &parser) {
    m_options.addTo (parser, SlaveHelp);
  }

  int ReadCommand::execute (int number, const std::vector<std::string> &arguments) {
    refuseArguments (arguments);
    const Values values = parse (m_options, {});
    ControlClient client (registry(), number);

    for (const int slave : values.slaves) {
      if (values.slaves.size() > 1) { // otherwise, the values have no meaning
        out() << "-- Slave " << slave << std::endl;
      }
      for (const int reference : values.references) {
        json request = target (values, slave, reference);
        request["count"] = values.count * values.valueSize();
        const std::vector<uint16_t> received = client.request ("read", request).at ("values");
        if (received.size() != request["count"].get<size_t>()) {
          throw std::runtime_error ("wrong number of values in the reply");
        }
        if (isBits (values.table)) {
          const std::unique_ptr<bool[]> bits (new bool[received.size()]);
          std::transform (received.begin(), received.end(), bits.get(), [] (uint16_t v) { return v != 0; });
          printBits (out(), values, reference, bits.get());
        }
        else {
          printRegisters (out(), values, reference, received.data());
        }
      }
    }
    return EXIT_SUCCESS;
  }

  WriteCommand::WriteCommand (std::ostream &out, std::ostream &err)
    : Command ("write", "[options] [--] values...",
               "Writes values in a slave of a server, even in the tables that are read-only for the\n"
               "masters, or in a slave behind a router. In a server, they are lost when it restarts:\n"
               "the JSON file gives the first values.\n\n"
               "  values     values to write from the reference given by -r. Two dashes come\n"
               "             before the negative values", out, err) {}

  void WriteCommand::addOptions (popl::OptionParser &parser) {
    m_options.addTo (parser, SlaveHelp);
  }

  int WriteCommand::execute (int number, const std::vector<std::string> &arguments) {
    if (arguments.empty()) {
      throw SyntaxError ("there is no value to write");
    }
    const Values values = parse (m_options, arguments);
    json request = target (values, values.slaves.front(), values.references.front());

    request["values"] = values.registers;
    for (const bool bit : values.bits) {
      request["values"].push_back (bit ? 1 : 0);
    }
    ControlClient (registry(), number).request ("write", request);
    err() << "Written " << values.count << " references." << std::endl;
    return EXIT_SUCCESS;
  }
}
