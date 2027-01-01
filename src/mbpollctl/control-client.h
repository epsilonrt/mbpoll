// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/message-socket.h"
#include "core/registry.h"

#include <chrono>

namespace mbpoll {

  // Connection to a running server or router
  class ControlClient {
    public:
      // Throws a std::runtime_error if this number is not in use
      ControlClient (const Registry &registry, int number);

      // Sends a command, with its parameters, and returns the reply. Throws a std::runtime_error
      // if the command is refused, or if there is no reply in time: a router may have to wait for
      // a slave, or for a link that is opened again.
      nlohmann::json request (const std::string &command, nlohmann::json parameters = nlohmann::json::object(),
                              std::chrono::milliseconds timeout = std::chrono::seconds (30));

    private:
      const int m_number;
      MessageSocket m_socket;
  };
}
