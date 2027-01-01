// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <string>

namespace mbpoll {

  // Puts the program in the background. After the constructor, two programs do the same work: the
  // one started by the user, which only waits for the result, and its child, which is the server.
  // On Linux and macOS, it must be built before any thread is started.
  class Daemon {
    public:
      // Throws a std::runtime_error
      Daemon();
      ~Daemon();
      Daemon (const Daemon &) = delete;
      Daemon &operator= (const Daemon &) = delete;

      bool isChild() const { return m_isChild; }

      // For the child: the result of its start, once. Throws a std::runtime_error if the first
      // program is no longer there: the user has given up.
      void ready (int number);
      void failed (const std::string &reason);

      // For the first program: the number of the server. Throws the reason of a failure.
      int wait();

    private:
      // One source file per system for the constructor and these functions
      bool send (const std::string &text);
      std::string receive(); // until the child closes the pipe, or ends
      void closePipe();

      static constexpr intptr_t None = -1;

      bool m_isChild = false;
      intptr_t m_pipe = None;
  };
}
