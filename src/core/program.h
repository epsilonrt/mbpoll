// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <iosfwd>
#include <popl.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace mbpoll {

  // Wrong command line: the message ends with an invitation to read the help
  class SyntaxError : public std::runtime_error {
    public:
      using std::runtime_error::runtime_error;
  };

  // What mbpoll2 and mbpollctl have in common: options -h, -V and -w, errors, exit code.
  //
  // It neither uses global variables nor calls exit(): the tests run it with their own streams.
  class Program {
    public:
      Program (std::string name, std::string synopsis, std::string description,
               std::ostream &out, std::ostream &err);
      virtual ~Program() = default;
      Program (const Program &) = delete;
      Program &operator= (const Program &) = delete;

      // Returns the exit code of the process
      int run (int argc, const char *const argv[]);

    protected:
      // Adds the options of the program to the common ones
      virtual void addOptions (popl::OptionParser &parser);

      // Does the work, with the arguments that are not options. Throws a SyntaxError if the
      // command line is wrong, any other std::exception if the work fails.
      virtual int execute (const std::vector<std::string> &arguments) = 0;

      std::ostream &out() const { return m_out; }   // values read, and nothing else
      std::ostream &err() const { return m_err; }   // settings, messages and errors

    private:
      void printHelp (const popl::OptionParser &parser) const;
      void printWarranty() const;

      const std::string m_name;
      const std::string m_synopsis;
      const std::string m_description;
      std::ostream &m_out;
      std::ostream &m_err;
  };
}
