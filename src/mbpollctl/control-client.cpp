// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpollctl/control-client.h"

#include <stdexcept>

namespace mbpoll {

  using nlohmann::json;

  namespace {

    LocalSocket connect (const Registry &registry, int number) {
      if (!registry.isRunning (number)) {
        throw std::runtime_error ("there is no running server or router with the number " +
                                  std::to_string (number) + ", see mbpollctl list");
      }
      try {
        return LocalSocket::connect (registry.socketPath (number));
      }
      catch (const std::runtime_error &e) { // its number is taken before its socket, and released after it
        throw std::runtime_error ("number " + std::to_string (number) +
                                  ": no connection, it may be starting or stopping. " + e.what());
      }
    }
  }

  ControlClient::ControlClient (const Registry &registry, int number)
    : m_number (number), m_socket (connect (registry, number)) {}

  json ControlClient::request (const std::string &command, json parameters, std::chrono::milliseconds timeout) {
    const auto end = std::chrono::steady_clock::now() + timeout;
    const std::string name = "number " + std::to_string (m_number) + ": ";

    parameters["version"] = ProtocolVersion;
    parameters["command"] = command;
    m_socket.push (parameters);
    for (;;) {
      const bool isHere = m_socket.exchange(); // its last reply may come with its departure
      if (const auto reply = m_socket.next()) {
        if (!reply->value ("ok", false)) {
          throw std::runtime_error (name + reply->value ("error", "unknown error"));
        }
        return *reply;
      }
      const auto left = std::chrono::duration_cast<std::chrono::milliseconds> (end - std::chrono::steady_clock::now());
      if (!isHere || left.count() <= 0) {
        throw std::runtime_error (name + (isHere ? "no reply" : "the connection was closed"));
      }
      m_socket.wait (static_cast<int> (left.count()));
    }
  }
}
