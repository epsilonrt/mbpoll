// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "check.h"
#include "core/number.h"
#include "mbpoll2/batch.h"

#include <sstream>

using namespace mbpoll;

// first-last@reference+quantity
static std::string batches (const std::string &list, int size, int max = 125) {
  std::ostringstream s;
  for (const Batch &b : makeBatches (parseNumberList ("x", list), size, max)) {
    s << b.first << '-' << b.last << '@' << b.reference << '+' << b.quantity << ' ';
  }
  return s.str();
}

int main() {
  CHECK (batches ("7", 10) == "0-1@7+10 ");
  CHECK (batches ("1:5", 1) == "0-5@1+5 ");
  CHECK (batches ("1,2,4,5", 1) == "0-2@1+2 2-4@4+2 ");
  // 32 bits
  CHECK (batches ("1,3,5", 2) == "0-3@1+6 ");
  CHECK (batches ("1,2", 2) == "0-1@1+2 1-2@2+2 ");
  // The order of the list is kept
  CHECK (batches ("2,1", 1) == "0-1@2+1 1-2@1+1 ");
  CHECK (batches ("1,1", 1) == "0-1@1+1 1-2@1+1 ");
  // Size of a request
  CHECK (batches ("1:126", 1) == "0-125@1+125 125-126@126+1 ");
  CHECK (batches ("1:2001", 1, 2000) == "0-2000@1+2000 2000-2001@2001+1 ");
  return 0;
}
