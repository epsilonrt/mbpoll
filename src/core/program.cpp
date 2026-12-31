// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/program.h"

#include "core/version.h"

#include <cstdlib>
#include <ostream>
#include <utility>

namespace mbpoll {

  Program::Program (std::string name, std::string synopsis, std::string description,
                    std::ostream &out, std::ostream &err)
    : m_name (std::move (name)), m_synopsis (std::move (synopsis)),
      m_description (std::move (description)), m_out (out), m_err (err) {}

  void Program::addOptions (popl::OptionParser &) {}

  int Program::run (int argc, const char *const argv[]) {
    try {
      popl::OptionParser parser ("Options");
      parser.set_strict();
      addOptions (parser);
      const auto help = parser.add<popl::Switch> ("h", "help", "print this help and exit");
      const auto version = parser.add<popl::Switch> ("V", "version", "print the version and exit");
      const auto warranty = parser.add<popl::Switch> ("w", "warranty", "print the warranty and exit");

      try {
        parser.parse (argc, argv);
      }
      catch (const popl::invalid_option &e) {
        throw SyntaxError (e.what());
      }

      // Asked for by the user: this is the result, it goes to the standard output
      if (help->is_set()) {
        printHelp (parser);
        return EXIT_SUCCESS;
      }
      if (version->is_set()) {
        m_out << MBPOLL_VERSION << std::endl;
        return EXIT_SUCCESS;
      }
      if (warranty->is_set()) {
        printWarranty();
        return EXIT_SUCCESS;
      }
      return execute (parser.non_option_args());
    }
    catch (const SyntaxError &e) {
      m_err << m_name << ": " << e.what() << " ! Try -h for help." << std::endl;
    }
    catch (const std::exception &e) {
      m_err << m_name << ": " << e.what() << "." << std::endl;
    }
    return EXIT_FAILURE;
  }

  void Program::printHelp (const popl::OptionParser &parser) const {
    m_out << "usage: " << m_name << " " << m_synopsis << "\n\n"
          << m_description << "\n\n" << parser.help() << std::flush;
  }

  void Program::printWarranty() const {
    m_out << m_name << " " MBPOLL_VERSION "\n"
          "Copyright (c) 2015-2026 Pascal JEAN and the contributors of mbpoll\n\n"
          "This program is free software: you can redistribute it and/or modify it under the\n"
          "terms of the GNU General Public License as published by the Free Software\n"
          "Foundation, either version 3 of the License, or (at your option) any later version.\n\n"
          "This program is distributed in the hope that it will be useful, but WITHOUT ANY\n"
          "WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A\n"
          "PARTICULAR PURPOSE. See the GNU General Public License for more details:\n"
          "<https://www.gnu.org/licenses/>.\n\n"
          "It includes other free software, whose licenses are installed with it:\n"
          "libmodbuspp and libmodbus (LGPL), JSON for Modern C++ and popl (MIT)." << std::endl;
  }
}
