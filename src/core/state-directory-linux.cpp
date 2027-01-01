// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Linux, and the other systems that follow the XDG specification
#include "core/files.h"

namespace mbpoll {

  std::string defaultStateDirectory() {
    return environment ("XDG_STATE_HOME", environment ("HOME", ".") + "/.local/state") + "/mbpoll";
  }
}
