# mbpoll 2

Instructions for Claude Code, shared by all the developers. Put your personal ones in `CLAUDE.local.md`, which git ignores.

Modbus command line utility (RTU and TCP) for Linux, macOS and Windows: master, server and router, plus `mbpollctl` to control the running servers and routers. Read `ROADMAP.md` before any design choice: it gives the content, the syntax and the accepted differences from mbpoll 1.

**State:** `mbpoll2` reads and writes as a master, with the options of mbpoll 1, and runs a server or a router in the background, or in the foreground with `-f` (`-S`, `-G`). `mbpollctl` controls them.

## Build and test

```sh
git submodule update --init --recursive
cmake -S . -B build && cmake --build build --parallel && ctest --test-dir build --output-on-failure
```

`-DCMAKE_BUILD_TYPE=Debug -DMBPOLL_SANITIZERS=ON` finds memory errors, and `-DMBPOLL_THREAD_SANITIZER=ON` data races between threads. `-DMBPOLL1=/usr/bin/mbpoll` runs the same commands with mbpoll 1 and compares the results; the CI does it on Linux with the published 1.5.10. `cmake -P tests/try-mbpoll2.cmake` does it all and writes a report for the users: keep it compatible with CMake 3.16. The version comes from the tags `v2.*`, see `cmake/MbpollVersion.cmake`.

## Branches

- `v2-dev`: development, target of the pull requests. `v2`: releases only.
- `master` and `dev` are for mbpoll 1. Never merge them here, nor the other way round: port a fix by hand.

## Rules

- **Compatibility first.** Same options, same displayed values and same exit codes as mbpoll 1, except for the differences listed in `ROADMAP.md`. Scripts depend on them. A new difference must be discussed before it is written.
- The standard output only contains the values read; everything else goes to the standard error.
- What concerns the protocol, the connection or the JSON files belongs to [libmodbuspp](https://github.com/epsilonrt/libmodbuspp). Do not work around a missing feature or a defect here: fix it there.
- Do not call libmodbus directly, and do not edit the submodules.
- The options are parsed with [our fork of popl](https://github.com/epsilonrt/popl), for both programs.
- The same code for the three systems: isolate what depends on the system, and keep it small. MSVC, MinGW, GCC and Clang must all build it.
- Nothing specific to a board: the GPIO lines have the numbers of the kernel (`/dev/gpiochipN`), and the manual page explains how to find them.
- The program must not need root privileges, nor be installed setuid.
- `doc/control-protocol.md` describes the messages between `mbpoll2` and `mbpollctl`: update it with them.
- Small classes with one role each, not one large file: read `doc/architecture.md` before adding a class, and update it.
- C++17, 2-space indentation, comments and messages in English.
- Each fix comes with a test that fails without it.

## Real devices

Never write to a real Modbus device, nor send a broadcast (address 0 in RTU), unless the developer has asked for that exact write: some registers hold a calibration or start a machine. Use a simulated server in the tests.

## Changes

- One logical change per commit, message in English that says why.
- An option that changes must be updated everywhere: help, manual page, shell completions, `ROADMAP.md`.
- `README.md` and `CONTRIBUTING.md` have CRLF line ends: keep them.
- Say what was tested, and on which systems. Do not present an untested platform as working.
