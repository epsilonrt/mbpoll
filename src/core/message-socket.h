// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/local-socket.h"

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <utility>

namespace mbpoll {

  // Version of the messages between mbpoll2 and mbpollctl, see doc/control-protocol.md
  constexpr int ProtocolVersion = 1;

  // Exchanges JSON messages, one per line. Only wait() waits.
  class MessageSocket {
    public:
      static constexpr size_t MaxSize = 1024 * 1024; // of a message

      explicit MessageSocket (LocalSocket socket) : m_socket (std::move (socket)) {}

      void push (const nlohmann::json &message);

      // Sends and receives what is possible now. False if the other end has left.
      bool exchange();

      // The next message, if it is complete. Throws a std::runtime_error if it is not JSON, or if
      // it is too long.
      std::optional<nlohmann::json> next();

      bool isSending() const { return !m_output.empty(); }
      bool wait (int ms);

    private:
      LocalSocket m_socket;
      std::string m_input, m_output;
  };
}
