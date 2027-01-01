// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "run.h"

#include <atomic>
#include <chrono>
#include <thread>

// mbpoll2 in another thread, until stop(). The constructor waits until it is in service, or ended.
class Running {
  public:
    explicit Running (std::vector<std::string> arguments) : m_stop (false), m_serving (false), m_ended (false) {
      arguments.push_back ("-f");
      m_thread = std::thread ([this, arguments] {
        m_result = run (arguments, [this] {
          m_serving = true; // asked for the first time once the link is open
          return m_stop.load();
        });
        m_ended = true;
      });
      while (!m_serving && !m_ended) {
        std::this_thread::sleep_for (std::chrono::milliseconds (5));
      }
    }
    ~Running() { stop(); }

    const Result &stop() {
      m_stop = true;
      return wait();
    }
    const Result &wait() {
      if (m_thread.joinable()) {
        m_thread.join();
      }
      return m_result;
    }
    bool ended() const { return m_ended; }

  private:
    std::atomic<bool> m_stop, m_serving, m_ended;
    Result m_result;
    std::thread m_thread;
};
