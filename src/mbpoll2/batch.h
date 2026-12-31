// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <vector>

namespace mbpoll {

  // Values that follow each other in the slave, read by a single request
  struct Batch {
    size_t first;     // index of its first reference in the list
    size_t last;      // index after its last one
    int reference;    // first reference to read
    int quantity;     // number of registers, or of bits
  };

  // Groups the references that follow each other, in the order of the list. "size" is the number
  // of registers, or of bits, to read from each reference, and "max" the most for a request.
  std::vector<Batch> makeBatches (const std::vector<int> &references, int size, int max);
}
