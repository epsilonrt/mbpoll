# mbpoll 2

Copyright © 2015-2026 Pascal JEAN, All rights reserved.

> **Version 2 is under development.** The alphas are for testing, not for production. For the stable version, see [mbpoll 1](https://github.com/epsilonrt/mbpoll/tree/master).

---

## Abstract

<a href="https://modbus.org/">
  <img src="doc/modbus.png" alt="Modbus Logo" align="right" valign="top">
</a>

mbpoll 2 is a command line utility to communicate with Modbus devices (RTU or TCP), on Linux, macOS and Windows. It works as a master, with the command line of mbpoll 1, and as a server or a router described by a JSON file. It is built on [libmodbuspp](https://github.com/epsilonrt/libmodbuspp).

| Feature | State |
|---|---|
| Read and write as a master, with the options of mbpoll 1 | done |
| 64-bit values: `int64`, `uint64`, `double` | done |
| Number of polls: `-N` | done |
| Modbus servers and routers described by JSON files, in the background or not | done |
| `mbpollctl`, to control them while they run | done |
| Output in JSON or CSV, RTU over TCP, any function code | planned |

The [roadmap](ROADMAP.md) gives the content, the dates and the differences from mbpoll 1. The first stable release is planned for 1 July 2027. It will install next to mbpoll 1, under the name `mbpoll2`.

> **Note:** mbpoll's output syntax and command line option syntax is similar to the original modpoll command line program published by proconX. However mbpoll is a completely independent project and based on different source code than the original modpoll program. mbpoll is distributed under the GPL license, but the original modpoll program is not covered by the GPL license.

## Install

Take the package of your system in the [releases](https://github.com/epsilonrt/mbpoll/releases), those whose version starts with 2. They install next to mbpoll 1 and need no other library.

| System | File |
|---|---|
| Debian 12 or later, Ubuntu 24.04 or later, Raspberry Pi OS | `mbpoll2_..._amd64.deb`, `_arm64.deb` or `_armhf.deb` (all the Raspberry Pi): `sudo apt install ./mbpoll2_..._arm64.deb` |
| macOS 11 or later, Intel and Apple Silicon | `mbpoll2_..._macos_universal.pkg` |
| Windows x64 | `mbpoll2-setup-....exe` |

The macOS and Windows packages are not signed: the system asks for a confirmation. The alphas are not in our APT repository.

## Build

You need git, CMake 3.16 or later and a C++17 compiler (GCC, Clang, MSVC or MinGW). The libraries are included.

```sh
git clone --recursive -b v2-dev https://github.com/epsilonrt/mbpoll.git mbpoll2
cd mbpoll2
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

The programs are in `build/bin`, or `build/bin/Release` with Visual Studio. They can be used without being installed.

### Test your platform

This command builds mbpoll2, runs its tests and writes a report to paste in a [test report](https://github.com/epsilonrt/mbpoll/issues/new/choose), even if everything works. No Modbus device is needed:

```sh
cmake -P tests/try-mbpoll2.cmake
```

The tests include servers and routers on TCP, controlled by `mbpollctl`. It can also read a real device, with the options of mbpoll2. It never writes in it:

```sh
cmake "-DREAD=-a 10 -b 38400 -r 1 -c 4 /dev/ttyUSB0" -P tests/try-mbpoll2.cmake
```

## Examples

Read 4 holding registers of the slave 10, once, on a serial port at 38400 bauds with an even parity:

```sh
mbpoll2 -1 -a 10 -b 38400 -P even -r 1 -c 4 /dev/ttyUSB0
```

Read two 32-bit floats in the input registers of a TCP device, 5 times, once per second:

```sh
mbpoll2 -N 5 -t 3:float -r 1 -c 2 192.168.1.10
```

Only keep the values, the settings and the messages go to the standard error:

```sh
mbpoll2 -1 -t 4:int64 -r 1 192.168.1.10 2>/dev/null
```

Write in the holding registers 1 and 2. The values follow the device; `--` is needed when one of them is negative:

```sh
mbpoll2 -t 4:int16 -r 1 192.168.1.10 -- -5 12
```

By default, the slave address is 1, the serial port is at 19200 bauds with an even parity, and the first register of a 32-bit or 64-bit value has its least significant bits (`-B` for the opposite). `mbpoll2 -h` displays all the options, described in the [manual page](doc/mbpoll2.1).

## Servers and routers

This file, `server.json`, describes a server with the slave 10 and its 4 holding registers:

```json
{
  "mode": "rtu",
  "connection": "/dev/ttyUSB0",
  "settings": "38400E1",
  "slaves": [
    {
      "id": 10,
      "blocks": [
        { "table": "holding-register", "quantity": 4, "values": [ 101, 102, 103, 104 ] }
      ]
    }
  ]
}
```

For Modbus TCP, use `"mode": "tcp"`, `"connection": "*"` and `"settings": "1502"`, the port. The [format of the file](https://github.com/epsilonrt/libmodbuspp/blob/master/doc/modbuspp_json.md) is that of libmodbuspp; it also describes the routers, started with `-G` instead of `-S`.

The server starts in the background and displays its number, which is given to `mbpollctl`:

```sh
mbpoll2 -S server.json
mbpollctl list
mbpollctl read 1 -a 10 -r 1 -c 4
mbpollctl write 1 -a 10 -r 2 123
mbpollctl log 1
mbpollctl stop 1
```

With `-f`, it stays in the foreground and its log goes to the standard error. An example of [systemd unit](contrib/mbpoll2@.service) is provided. All the commands are in the manual page of [mbpollctl](doc/mbpollctl.1).

## Coming from mbpoll 1

Your commands work with `mbpoll2`, with the same values displayed. The few differences are listed in the [roadmap](ROADMAP.md#differences-from-mbpoll-1). Any other difference is a bug: please [report it](https://github.com/epsilonrt/mbpoll/issues).

## Contributing

Ideas, tests and pull requests are welcome. We especially need [testers for the platforms we do not have](ROADMAP.md#platforms).

Please read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting. Pull requests for version 2 must target the `v2-dev` branch.

## License

mbpoll is free software licensed under the [GNU General Public License v3.0](COPYING).
