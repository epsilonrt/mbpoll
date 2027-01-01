// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/local-socket.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#include <utility>

namespace mbpoll {

  namespace {

    [[noreturn]] void fail (const std::string &path, int error) {
      throw std::runtime_error ("Socket " + path + ": " + std::strerror (error));
    }

    sockaddr_un address (const std::string &path) {
      sockaddr_un a {};

      if (path.size() >= sizeof (a.sun_path)) {
        throw std::runtime_error ("The path " + path + " is too long for a socket (" +
                                  std::to_string (sizeof (a.sun_path) - 1) +
                                  " characters at most): set MBPOLL_STATE_DIR to a shorter directory");
      }
      a.sun_family = AF_UNIX;
      std::memcpy (a.sun_path, path.c_str(), path.size());
      return a;
    }

    void prepare (int fd) {
      ::fcntl (fd, F_SETFD, FD_CLOEXEC);
      ::fcntl (fd, F_SETFL, O_NONBLOCK);
#ifdef SO_NOSIGPIPE // otherwise, send() has an option for it
      const int on = 1;
      ::setsockopt (fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof (on));
#endif
    }

#ifdef MSG_NOSIGNAL
    constexpr int SendFlags = MSG_NOSIGNAL;
#else
    constexpr int SendFlags = 0;
#endif

    int result (ssize_t rc) {
      return rc >= 0 ? static_cast<int> (rc)
             : errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ? 0 : -1;
    }
  }

  LocalSocket &LocalSocket::operator= (LocalSocket &&other) noexcept {
    std::swap (m_handle, other.m_handle);
    return *this;
  }

  void LocalSocket::close() {
    if (isOpen()) {
      ::close (static_cast<int> (m_handle));
      m_handle = None;
    }
  }

  LocalSocket LocalSocket::listen (const std::string &path) {
    const sockaddr_un a = address (path);
    LocalSocket s (::socket (AF_UNIX, SOCK_STREAM, 0));

    if (!s.isOpen()) {
      fail (path, errno);
    }
    prepare (static_cast<int> (s.m_handle));
    const mode_t mask = ::umask (0177);
    const int rc = ::bind (static_cast<int> (s.m_handle), reinterpret_cast<const sockaddr *> (&a), sizeof (a));
    const int error = errno;
    ::umask (mask);
    if (rc != 0) {
      fail (path, error);
    }
    if (::listen (static_cast<int> (s.m_handle), 8) != 0) {
      fail (path, errno);
    }
    return s;
  }

  LocalSocket LocalSocket::connect (const std::string &path) {
    const sockaddr_un a = address (path);
    LocalSocket s (::socket (AF_UNIX, SOCK_STREAM, 0));

    if (!s.isOpen() || ::connect (static_cast<int> (s.m_handle), reinterpret_cast<const sockaddr *> (&a),
                                  sizeof (a)) != 0) {
      fail (path, errno);
    }
    prepare (static_cast<int> (s.m_handle));
    return s;
  }

  LocalSocket LocalSocket::accept() {
    LocalSocket s (::accept (static_cast<int> (m_handle), nullptr, nullptr));

    if (s.isOpen()) {
      prepare (static_cast<int> (s.m_handle));
    }
    return s;
  }

  int LocalSocket::receive (char *data, size_t size) {
    const ssize_t rc = ::recv (static_cast<int> (m_handle), data, size, 0);

    return rc == 0 ? -1 : result (rc);
  }

  int LocalSocket::send (const char *data, size_t size) {
    return result (::send (static_cast<int> (m_handle), data, size, SendFlags));
  }

  bool LocalSocket::wait (Event event, int ms) {
    pollfd p {static_cast<int> (m_handle), static_cast<short> (event == Event::Readable ? POLLIN : POLLOUT), 0};

    return ::poll (&p, 1, ms) > 0;
  }
}
