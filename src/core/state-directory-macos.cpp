// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/files.h"

namespace mbpoll {

  std::string defaultStateDirectory() {
    return environment ("HOME", ".") + "/Library/Application Support/mbpoll";
  }
}
