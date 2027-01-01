// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "mbpoll2/daemon.h"

#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <unistd.h>

namespace mbpoll {

  namespace {

    [[noreturn]] void fail (const std::string &what) {
      throw std::runtime_error ("Cannot start in the background, " + what + ": " + std::strerror (errno));
    }

    // Otherwise, a program that reads the output of the command would wait for the end of the server
    void leaveTerminal() {
      const int null = ::open ("/dev/null", O_RDWR);

      if (null >= 0) {
        for (const int fd : {STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO}) {
          ::dup2 (null, fd);
        }
        if (null > STDERR_FILENO) {
          ::close (null);
        }
      }
    }
  }

  Daemon::Daemon() {
    int fds[2];

    if (::pipe (fds) != 0) {
      fail ("pipe");
    }
    const pid_t pid = ::fork();
    if (pid < 0) {
      const int error = errno;
      ::close (fds[0]);
      ::close (fds[1]);
      errno = error;
      fail ("fork");
    }
    m_isChild = pid == 0;
    m_pipe = fds[m_isChild ? 1 : 0];
    ::close (fds[m_isChild ? 0 : 1]);
    if (m_isChild) {
      ::fcntl (static_cast<int> (m_pipe), F_SETFD, FD_CLOEXEC);
      ::setsid(); // neither Ctrl-C nor the end of the terminal
      std::signal (SIGPIPE, SIG_IGN);
      leaveTerminal();
    }
  }

  bool Daemon::send (const std::string &text) {
    size_t sent = 0;

    while (sent < text.size()) {
      const ssize_t n = ::write (static_cast<int> (m_pipe), text.data() + sent, text.size() - sent);
      if (n < 0 && errno != EINTR) {
        return false;
      }
      sent += n > 0 ? static_cast<size_t> (n) : 0;
    }
    return true;
  }

  std::string Daemon::receive() {
    std::string text;
    char data[256];

    for (;;) {
      const ssize_t n = ::read (static_cast<int> (m_pipe), data, sizeof (data));
      if (n == 0 || (n < 0 && errno != EINTR)) {
        return text;
      }
      text.append (data, n > 0 ? static_cast<size_t> (n) : 0);
    }
  }

  void Daemon::closePipe() {
    if (m_pipe != None) {
      ::close (static_cast<int> (m_pipe));
      m_pipe = None;
    }
  }
}
