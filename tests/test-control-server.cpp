// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// The local socket, and the clients that do not behave well
#include "check.h"
#include "mbpoll2/control-server.h"

#include <chrono>
#include <cstdio>
#include <stdexcept>
#include <thread>

using namespace mbpoll;
using nlohmann::json;

namespace {

  const std::string Path = "control.sock";

  json handle (const json &request) {
    const std::string command = request.at ("command");
    if (command == "echo") {
      return {{"text", request.at ("text")}};
    }
    throw std::runtime_error ("unknown command: " + command);
  }

  // Bytes sent without any check
  void sendRaw (LocalSocket &socket, const std::string &text) {
    CHECK (socket.send (text.data(), text.size()) == static_cast<int> (text.size()));
  }

  // The next line, or "closed". The server runs in this thread: it must never wait.
  std::string receive (ControlServer &server, LocalSocket &socket) {
    std::string line;
    for (int i = 0; i < 400; i++) {
      char c;
      int n;
      const auto start = std::chrono::steady_clock::now();
      server.poll();
      CHECK (std::chrono::steady_clock::now() - start < std::chrono::seconds (1));
      while ((n = socket.receive (&c, 1)) == 1) {
        if (c == '\n') {
          return line;
        }
        line += c;
      }
      if (n < 0) {
        return "closed";
      }
      std::this_thread::sleep_for (std::chrono::milliseconds (5));
    }
    return "nothing";
  }

  std::string error (const std::string &line) {
    const json reply = json::parse (line);
    CHECK (reply.at ("version") == 1 && reply.at ("ok") == false);
    return reply.at ("error");
  }

  void exchanges() {
    ControlServer server (Path, handle);
    LocalSocket a = LocalSocket::connect (Path), b = LocalSocket::connect (Path);
    const std::string echo = "{\"version\":1,\"command\":\"echo\",\"text\":\"";

    // Two requests at once, and a request in two parts while another client is served
    sendRaw (a, echo + "one\"}\n" + echo + "two\"}\n{\"version\":1,\"comm");
    CHECK (json::parse (receive (server, a)) == json ({{"version", 1}, {"ok", true}, {"text", "one"}}));
    CHECK (json::parse (receive (server, a)).at ("text") == "two");
    sendRaw (b, echo + "b\"}\n");
    CHECK (json::parse (receive (server, b)).at ("text") == "b");
    sendRaw (a, "and\":\"echo\",\"text\":\"three\"}\n");
    CHECK (json::parse (receive (server, a)).at ("text") == "three");

    // Refused, but the connection goes on
    sendRaw (a, "{\"version\":1,\"command\":\"jump\"}\n");
    CHECK (error (receive (server, a)) == "unknown command: jump");
    sendRaw (a, "{\"version\":1}\n");
    CHECK (!error (receive (server, a)).empty());
    for (const std::string version : {"", "\"version\":2,", "\"version\":\"1\","}) {
      sendRaw (a, "{" + version + "\"command\":\"echo\",\"text\":\"\"}\n");
      CHECK (error (receive (server, a)).find ("version of the protocol") != std::string::npos);
    }

    // What follows would not be understood
    sendRaw (a, "hello\n");
    CHECK (error (receive (server, a)) == "this is not a JSON object");
    CHECK (receive (server, a) == "closed");
    sendRaw (b, echo + "b\"}\n");
    CHECK (json::parse (receive (server, b)).at ("text") == "b");
  }

  void silentClients() {
    ControlServer server (Path, handle, std::chrono::milliseconds (300));
    std::vector<LocalSocket> silent;
    for (int i = 0; i < ControlServer::MaxClients; i++) {
      silent.push_back (LocalSocket::connect (Path));
    }
    sendRaw (silent[0], "{\"version\":");
    server.poll();

    // It waits for a place, which the others lose
    LocalSocket late = LocalSocket::connect (Path);
    sendRaw (late, "{\"version\":1,\"command\":\"echo\",\"text\":\"late\"}\n");
    CHECK (json::parse (receive (server, late)).at ("text") == "late");
    for (LocalSocket &s : silent) {
      CHECK (receive (server, s) == "closed");
    }
  }

  void longMessages() {
    ControlServer server (Path, handle);
    const auto exchange = [&server] (size_t size) {
      LocalSocket socket = LocalSocket::connect (Path);
      const std::string text = "{\"version\":1,\"command\":\"echo\",\"text\":\"" + std::string (size, 'x') + "\"}\n";
      for (size_t sent = 0; sent < text.size();) {
        const int n = socket.send (text.data() + sent, text.size() - sent);
        if (n < 0) {
          break; // refused before the end
        }
        sent += static_cast<size_t> (n);
        server.poll();
      }
      return receive (server, socket);
    };
    const std::string reply = exchange (500000);
    CHECK (json::parse (reply).at ("text").get<std::string>().size() == 500000);
    const std::string refused = exchange (2 * MessageSocket::MaxSize);
    CHECK (refused == "closed" || error (refused) == "message too long");
    CHECK (json::parse (exchange (10)).at ("ok") == true);
  }

  void paths() {
    const auto message = [] (const std::string &path) {
      try {
        ControlServer server (path, handle);
      }
      catch (const std::runtime_error &e) {
        return std::string (e.what());
      }
      return std::string();
    };
    CHECK (message (std::string (200, 'x')).find ("MBPOLL_STATE_DIR") != std::string::npos);
    CHECK (message ("no-such-directory/1.sock").find ("no-such-directory") != std::string::npos);
    CHECK (message (Path).empty() && message (Path).empty()); // the file is removed at the end
  }
}

int main() {
  std::remove (Path.c_str());
  exchanges();
  silentClients();
  longMessages();
  paths();
  return 0;
}
