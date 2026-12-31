// Copyright (c) 2027 Pascal JEAN and the contributors of mbpoll
// SPDX-License-Identifier: GPL-3.0-or-later
// GPIO character device, version 2 of its interface: Linux 5.10 or later
#include "mbpoll2/rts-pin.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <linux/gpio.h>
#include <stdexcept>
#include <sys/ioctl.h>
#include <unistd.h>

namespace mbpoll {

  namespace {

    // Closes the chip, even if an exception is thrown
    struct Chip {
      explicit Chip (const std::string &path) : fd (::open (path.c_str(), O_RDWR | O_CLOEXEC)) {}
      ~Chip() {
        if (fd >= 0) {
          ::close (fd);
        }
      }
      Chip (const Chip &) = delete;
      Chip &operator= (const Chip &) = delete;
      const int fd;
    };

    // The names given by the kernel fill the whole array, or end with a zero
    template <size_t N>
    std::string toString (const char (&name)[N]) {
      return std::string (name, ::strnlen (name, N));
    }

    [[noreturn]] void fail (const std::string &what, int error) {
      std::string text = "Cannot use " + what + " for RTS: " + std::strerror (error);
      if (error == EACCES || error == EPERM) {
        text += ". Your user must be in the group of this file, often gpio";
      }
      else if (error == ENOENT) {
        text += ". The command gpiodetect gives the list of the chips";
      }
      else if (error == EBUSY || error == EINVAL) {
        text += ". This pin may have another function on this board, or be used by another program";
      }
      throw std::runtime_error (text);
    }
  }

  RtsPin::RtsPin (const GpioLine &line, Rts rts) {
    const std::string path = "/dev/gpiochip" + std::to_string (line.chip);
    const Chip chip (path);
    if (chip.fd < 0) {
      fail (path, errno);
    }
    gpiochip_info chipInfo {};
    if (::ioctl (chip.fd, GPIO_GET_CHIPINFO_IOCTL, &chipInfo) < 0) {
      fail (path, errno);
    }
    const unsigned offset = static_cast<unsigned> (line.offset);
    if (offset >= chipInfo.lines) {
      throw std::runtime_error ("Cannot use the line " + std::to_string (offset) + " of " + path +
                                " for RTS: its lines are 0 to " +
                                std::to_string (chipInfo.lines - 1));
    }
    const std::string what = "the line " + std::to_string (offset) + " of " + path;
    gpio_v2_line_info lineInfo {};
    lineInfo.offset = offset;
    if (::ioctl (chip.fd, GPIO_V2_GET_LINEINFO_IOCTL, &lineInfo) < 0) {
      fail (what, errno);
    }

    // The first level is given with the request: the driver never sends by mistake
    gpio_v2_line_request request {};
    request.offsets[0] = offset;
    request.num_lines = 1;
    std::strcpy (request.consumer, "mbpoll2");
    request.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
    request.config.num_attrs = 1;
    request.config.attrs[0].mask = 1;
    request.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
    request.config.attrs[0].attr.values = rts == Rts::Sending ? 1 : 0;
    if (::ioctl (chip.fd, GPIO_V2_GET_LINE_IOCTL, &request) < 0) {
      const int error = errno;
      const std::string consumer = toString (lineInfo.consumer);
      fail (error == EBUSY && !consumer.empty() ? what + ", used by " + consumer + "," : what, error);
    }
    m_fd = request.fd;

    m_description = "gpiochip" + std::to_string (line.chip) + " [" + toString (chipInfo.label) +
                    "] line " + std::to_string (offset);
    const std::string name = toString (lineInfo.name);
    if (!name.empty()) {
      m_description += " \"" + name + '"';
    }
  }

  RtsPin::~RtsPin() {
    ::close (m_fd);
  }

  void RtsPin::set (bool on) {
    gpio_v2_line_values values {};
    values.mask = 1;
    values.bits = on ? 0 : 1;
    // Called during the transmission: the slave does not respond if it fails
    (void) ::ioctl (m_fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &values);
  }
}
