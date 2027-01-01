// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/daemon.h"
#include "core/number.h"
#include "core/registry.h"

#include <csignal>
#include <stdexcept>

namespace mbpoll {

  namespace {

    // The first letter of the result, before the number or the reason
    constexpr char Ready = '+', Failed = '-';
  }

  Daemon::~Daemon() {
    closePipe();
  }

  void Daemon::ready (int number) {
    const bool isSent = send (Ready + std::to_string (number));

    closePipe();
    if (!isSent) {
      throw std::runtime_error ("interrupted before the end of the start");
    }
  }

  void Daemon::failed (const std::string &reason) {
    if (m_pipe != None) { // otherwise, the first program has already ended
      send (Failed + reason);
      closePipe();
    }
  }

  int Daemon::wait() {
    std::signal (SIGINT, SIG_DFL); // Ctrl-C gives up
    const std::string result = receive();
    closePipe();
    if (result.empty()) {
      throw std::runtime_error ("the background program ended without any reason");
    }
    if (result[0] == Failed) {
      throw std::runtime_error (result.substr (1));
    }
    return static_cast<int> (parseInteger ("number", result.substr (1), 1, Registry::MaxNumber, 10));
  }
}
