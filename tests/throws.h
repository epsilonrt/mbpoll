// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/syntax-error.h"

#include <iostream>
#include <string>

// Returns true if the function throws a SyntaxError whose message contains this text
template <class Function>
bool refused (Function f, const std::string &text = "") {
  try {
    f();
  }
  catch (const mbpoll::SyntaxError &e) {
    if (std::string (e.what()).find (text) == std::string::npos) {
      std::cerr << "unexpected message: " << e.what() << std::endl;
      return false;
    }
    return true;
  }
  return false;
}
