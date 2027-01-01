// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "core/message-socket.h"

#include <chrono>
#include <functional>
#include <list>
#include <string>

namespace mbpoll {

  // Answers the requests of mbpollctl, on a local socket. It never waits for them: a client that
  // says nothing, or the beginning of a request, does not delay the server.
  class ControlServer {
    public:
      // Gives the reply, without its version, or throws the error to reply
      using Handler = std::function<nlohmann::json (const nlohmann::json &request)>;

      static constexpr int MaxClients = 8;

      // Throws a std::runtime_error
      ControlServer (const std::string &path, Handler handler,
                     std::chrono::milliseconds clientTimeout = std::chrono::seconds (5));
      ~ControlServer();
      ControlServer (const ControlServer &) = delete;
      ControlServer &operator= (const ControlServer &) = delete;

      // To be called often
      void poll();

    private:
      struct Client {
        MessageSocket socket;
        std::chrono::steady_clock::time_point time; // of its last request
      };

      bool serve (Client &client);
      nlohmann::json reply (const nlohmann::json &request) const;

      const std::string m_path;
      const Handler m_handler;
      const std::chrono::milliseconds m_clientTimeout;
      LocalSocket m_socket;
      std::list<Client> m_clients;
  };
}
