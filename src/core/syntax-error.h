// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <stdexcept>

namespace mbpoll {

  // Wrong command line: the message ends with an invitation to read the help
  class SyntaxError : public std::runtime_error {
    public:
      using std::runtime_error::runtime_error;
  };
}
