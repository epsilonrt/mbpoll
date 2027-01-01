// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/message-socket.h"

#include <stdexcept>

namespace mbpoll {

  using nlohmann::json;

  void MessageSocket::push (const json &message) {
    // The name of a file may not be in UTF-8
    m_output += message.dump (-1, ' ', false, json::error_handler_t::replace) + '\n';
  }

  bool MessageSocket::exchange() {
    char data[4096];
    int n;

    while (!m_output.empty() && (n = m_socket.send (m_output.data(), m_output.size())) != 0) {
      if (n < 0) {
        return false;
      }
      m_output.erase (0, static_cast<size_t> (n));
    }
    while (m_input.size() <= MaxSize && (n = m_socket.receive (data, sizeof (data))) != 0) {
      if (n < 0) {
        return false;
      }
      m_input.append (data, static_cast<size_t> (n));
    }
    return true;
  }

  std::optional<json> MessageSocket::next() {
    const size_t end = m_input.find ('\n');

    if (end == std::string::npos) {
      if (m_input.size() > MaxSize) {
        m_input.clear();
        throw std::runtime_error ("message too long");
      }
      return std::nullopt;
    }
    const std::string line = m_input.substr (0, end);
    m_input.erase (0, end + 1);
    json message = json::parse (line, nullptr, false);
    if (!message.is_object()) {
      throw std::runtime_error ("this is not a JSON object");
    }
    return message;
  }

  bool MessageSocket::wait (int ms) {
    return m_socket.wait (isSending() ? LocalSocket::Event::Writable : LocalSocket::Event::Readable, ms);
  }
}
