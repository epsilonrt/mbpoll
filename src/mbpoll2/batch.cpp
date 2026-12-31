// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/batch.h"

namespace mbpoll {

  std::vector<Batch> makeBatches (const std::vector<int> &references, int size, int max) {
    std::vector<Batch> batches;

    for (size_t i = 0; i < references.size(); i++) {
      if (!batches.empty()) {
        Batch &b = batches.back();

        if (references[i] == b.reference + b.quantity && b.quantity + size <= max) {
          b.last = i + 1;
          b.quantity += size;
          continue;
        }
      }
      batches.push_back ({i, i + 1, references[i], size});
    }
    return batches;
  }
}
