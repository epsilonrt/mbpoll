// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

namespace mbpoll {

  // End asked by the user or by the system, while the program runs

  void catchInterrupt();   // Ctrl-C
  void catchTermination(); // for a server: service manager, end of the session, closed terminal

  // True once one of them has arrived
  bool stopRequested();
}
