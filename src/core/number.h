// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mbpoll {

  // Numbers of the command line. The whole text must be a number, otherwise these functions
  // throw a SyntaxError, where "name" is what the number is for.

  // With the base 0, 0x10 is hexadecimal and 010 is octal, as in mbpoll 1
  int64_t parseInteger (const std::string &name, const std::string &text, int64_t min, int64_t max,
                        int base = 0);
  uint64_t parseUnsigned (const std::string &name, const std::string &text, int base = 0);
  double parseReal (const std::string &name, const std::string &text, double min, double max);

  // List such as 32,33,36:40. The bounds of a range may be in any order.
  std::vector<int> parseNumberList (const std::string &name, const std::string &text);

  std::string lowerCase (std::string text);

  // Index of a word in a list of words in lower case; the case of the text has no effect
  int parseChoice (const std::string &name, const std::string &text,
                   const std::vector<std::string> &words);

  // [32,33,36], to display it
  std::string toText (const std::vector<int> &list);
}
