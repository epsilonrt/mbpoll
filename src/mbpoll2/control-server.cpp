// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/control-server.h"

#include <cstdio>
#include <stdexcept>
#include <utility>

namespace mbpoll {

  using nlohmann::json;

  namespace {

    json failure (const std::string &reason) {
      return {{"version", ProtocolVersion}, {"ok", false}, {"error", reason}};
    }
  }

  ControlServer::ControlServer (const std::string &path, Handler handler,
                                std::chrono::milliseconds clientTimeout)
    : m_path (path), m_handler (std::move (handler)), m_clientTimeout (clientTimeout),
      m_socket (LocalSocket::listen (path)) {}

  ControlServer::~ControlServer() {
    m_clients.clear();
    m_socket.close();
    std::remove (m_path.c_str());
  }

  void ControlServer::poll() {
    while (m_clients.size() < MaxClients) {
      LocalSocket client = m_socket.accept();
      if (!client.isOpen()) {
        break;
      }
      m_clients.push_back ({MessageSocket (std::move (client)), std::chrono::steady_clock::now()});
    }
    m_clients.remove_if ([this] (Client & client) { return !serve (client); });
  }

  // False when the client has to be forgotten
  bool ControlServer::serve (Client &client) {
    const bool isHere = client.socket.exchange();
    const auto now = std::chrono::steady_clock::now();

    try {
      while (const auto request = client.socket.next()) {
        client.socket.push (reply (*request));
        client.time = now;
      }
    }
    catch (const std::runtime_error &e) { // the rest would not be understood
      client.socket.push (failure (e.what()));
      client.socket.exchange();
      return false;
    }
    return isHere && client.socket.exchange() && now - client.time < m_clientTimeout;
  }

  json ControlServer::reply (const json &request) const {
    try {
      const auto version = request.find ("version");
      if (version == request.end() || *version != ProtocolVersion) {
        return failure ("unknown version of the protocol, " + std::to_string (ProtocolVersion) +
                        " is expected: use the mbpollctl installed with this mbpoll2");
      }
      json answer = m_handler (request);
      answer["version"] = ProtocolVersion;
      answer["ok"] = true;
      return answer;
    }
    catch (const std::exception &e) {
      return failure (e.what());
    }
  }
}
