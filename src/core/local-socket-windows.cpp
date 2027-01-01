// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// Windows 10 version 1803, or later
#include "core/local-socket.h"

#include <winsock2.h>
#include <afunix.h>

#include <cstring>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace mbpoll {

  namespace {

    // Needed once by the program, before any other call
    void startSockets() {
      static const int rc = [] {
        WSADATA data;
        return ::WSAStartup (MAKEWORD (2, 2), &data);
      }();
      if (rc != 0) {
        throw std::runtime_error ("Sockets: " + std::system_category().message (rc));
      }
    }

    [[noreturn]] void fail (const std::string &path) {
      const int error = ::WSAGetLastError();

      if (error == WSAEAFNOSUPPORT) {
        throw std::runtime_error ("Windows 10 version 1803 or later is needed to control a server");
      }
      throw std::runtime_error ("Socket " + path + ": " + std::system_category().message (error));
    }

    // The address is in UTF-8, unlike the other names of files of the program
    std::string utf8 (const std::string &text) {
      std::wstring wide (text.size() + 1, L'\0');
      wide.resize (static_cast<size_t> (::MultiByteToWideChar (CP_ACP, 0, text.c_str(),
                                        static_cast<int> (text.size()), &wide[0], static_cast<int> (wide.size()))));
      std::string narrow (wide.size() * 3 + 1, '\0');
      narrow.resize (static_cast<size_t> (::WideCharToMultiByte (CP_UTF8, 0, wide.c_str(),
                                          static_cast<int> (wide.size()), &narrow[0],
                                          static_cast<int> (narrow.size()), nullptr, nullptr)));
      return narrow;
    }

    sockaddr_un address (const std::string &path) {
      sockaddr_un a {};
      const std::string name = utf8 (path);

      if (name.size() >= sizeof (a.sun_path)) {
        throw std::runtime_error ("The path " + path + " is too long for a socket (" +
                                  std::to_string (sizeof (a.sun_path) - 1) +
                                  " characters at most): set MBPOLL_STATE_DIR to a shorter directory");
      }
      a.sun_family = AF_UNIX;
      std::memcpy (a.sun_path, name.c_str(), name.size());
      return a;
    }

    SOCKET native (intptr_t handle) {
      return static_cast<SOCKET> (handle);
    }

    void prepare (SOCKET s) {
      u_long on = 1;
      ::ioctlsocket (s, FIONBIO, &on);
    }

    int result (int rc) {
      return rc != SOCKET_ERROR ? rc : ::WSAGetLastError() == WSAEWOULDBLOCK ? 0 : -1;
    }
  }

  LocalSocket &LocalSocket::operator= (LocalSocket &&other) noexcept {
    std::swap (m_handle, other.m_handle);
    return *this;
  }

  void LocalSocket::close() {
    if (isOpen()) {
      ::closesocket (native (m_handle));
      m_handle = None;
    }
  }

  LocalSocket LocalSocket::listen (const std::string &path) {
    startSockets();
    const sockaddr_un a = address (path);
    LocalSocket s (static_cast<intptr_t> (::socket (AF_UNIX, SOCK_STREAM, 0)));

    if (!s.isOpen() ||
        ::bind (native (s.m_handle), reinterpret_cast<const sockaddr *> (&a), sizeof (a)) != 0 ||
        ::listen (native (s.m_handle), 8) != 0) {
      fail (path);
    }
    prepare (native (s.m_handle));
    return s;
  }

  LocalSocket LocalSocket::connect (const std::string &path) {
    startSockets();
    const sockaddr_un a = address (path);
    LocalSocket s (static_cast<intptr_t> (::socket (AF_UNIX, SOCK_STREAM, 0)));

    if (!s.isOpen() ||
        ::connect (native (s.m_handle), reinterpret_cast<const sockaddr *> (&a), sizeof (a)) != 0) {
      fail (path);
    }
    prepare (native (s.m_handle));
    return s;
  }

  LocalSocket LocalSocket::accept() {
    LocalSocket s (static_cast<intptr_t> (::accept (native (m_handle), nullptr, nullptr)));

    if (s.isOpen()) {
      prepare (native (s.m_handle));
    }
    return s;
  }

  int LocalSocket::receive (char *data, size_t size) {
    const int rc = ::recv (native (m_handle), data, static_cast<int> (size), 0);

    return rc == 0 ? -1 : result (rc);
  }

  int LocalSocket::send (const char *data, size_t size) {
    return result (::send (native (m_handle), data, static_cast<int> (size), 0));
  }

  bool LocalSocket::wait (Event event, int ms) {
    WSAPOLLFD p {native (m_handle), static_cast<SHORT> (event == Event::Readable ? POLLRDNORM : POLLWRNORM), 0};

    return ::WSAPoll (&p, 1, ms) > 0;
  }
}
