// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace mbpoll {

  // A socket between two programs of this computer, whose address is a file (AF_UNIX). Only
  // wait() waits.
  class LocalSocket {
    public:
      LocalSocket() = default;
      ~LocalSocket() { close(); }
      LocalSocket (LocalSocket &&other) noexcept : m_handle (other.m_handle) { other.m_handle = None; }
      LocalSocket &operator= (LocalSocket &&other) noexcept;

      // Both throw a std::runtime_error. The file must not exist, and only this user may connect.
      static LocalSocket listen (const std::string &path);
      static LocalSocket connect (const std::string &path);

      bool isOpen() const { return m_handle != None; }
      void close();

      // Not open if there is no client
      LocalSocket accept();

      // Number of bytes, 0 if nothing can be done now, -1 if the other end has left
      int receive (char *data, size_t size);
      int send (const char *data, size_t size);

      enum class Event { Readable, Writable };
      // False after this time
      bool wait (Event event, int ms);

    private:
      static constexpr intptr_t None = -1;
      explicit LocalSocket (intptr_t handle) : m_handle (handle) {}

      intptr_t m_handle = None;
  };
}
