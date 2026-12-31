// Copyright (c) 2026 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Slaves for tests/compare-with-mbpoll1, until the end of the standard input:
//   run-device tcp-port
// Writes the name of a simulated serial port connected to the same slaves.
#include "device.h"

#include <limits>
#include <serial-line.h>

int main (int, char *argv[]) {
  SerialLine line;
  Device tcp (Modbus::Tcp, "127.0.0.1", argv[1]);
  Device rtu (Modbus::Rtu, line.port (0), "19200E1");

  std::cout << line.port (1) << std::endl;
  std::cin.ignore (std::numeric_limits<std::streamsize>::max());
  return 0;
}
