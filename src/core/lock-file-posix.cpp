// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
#include "core/lock-file.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

namespace mbpoll {

  namespace {

    // False if the file was removed by its previous owner after it was opened here
    bool isStillThere (int fd, const std::string &path) {
      struct stat a, b;
      return ::fstat (fd, &a) == 0 && ::stat (path.c_str(), &b) == 0 && a.st_ino == b.st_ino &&
             a.st_dev == b.st_dev;
    }
  }

  LockFile::LockFile (const std::string &path, Mode mode) : m_path (path) {
    while (!isTaken() && !m_isHeldByAnother) {
      const int fd = ::open (path.c_str(), O_RDWR | O_CLOEXEC | (mode == Create ? O_CREAT : 0), 0600);

      if (fd < 0) {
        if (errno == ENOENT && mode == OnlyIfExists) {
          return;
        }
        throw std::runtime_error ("Cannot open " + path + ": " + std::strerror (errno));
      }
      if (::flock (fd, LOCK_EX | LOCK_NB) != 0) {
        const int error = errno;
        ::close (fd);
        if (error != EWOULDBLOCK) {
          throw std::runtime_error ("Cannot lock " + path + ": " + std::strerror (error));
        }
        m_isHeldByAnother = true;
      }
      else if (isStillThere (fd, path)) {
        m_handle = fd;
      }
      else {
        ::close (fd);
      }
    }
  }

  LockFile::~LockFile() {
    if (isTaken()) {
      ::unlink (m_path.c_str()); // before the end of the lock: then, it may belong to another one
      ::close (static_cast<int> (m_handle));
    }
  }
}
