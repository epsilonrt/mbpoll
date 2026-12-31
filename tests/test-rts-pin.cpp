// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// The RtsPin of the system. Its errors only: a test must not drive a line of the computer.
#include "check.h"
#include "mbpoll2/rts-pin.h"

#include <stdexcept>
#include <string>

int main() {
  std::string error;
  try {
    mbpoll::RtsPin ({9999, 7}, mbpoll::Rts::AfterSending);
  }
  catch (const std::runtime_error &e) {
    error = e.what();
  }
#ifdef __linux__
  CHECK (error.find ("Cannot use /dev/gpiochip9999 for RTS: No such file or directory") == 0);
  CHECK (error.find ("gpiodetect") != std::string::npos);
#else
  CHECK (error == "A GPIO line can be used for RTS only on Linux");
#endif
  return 0;
}
