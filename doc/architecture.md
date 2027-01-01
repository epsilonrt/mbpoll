# Architecture of mbpoll 2

mbpoll 1 is one large C file around one global structure. Version 2 is made of small classes, each with one role, that can be tested without a device and without starting the program. This page says where the code goes. It changes with the code: correct it when a better division appears.

## Layers

```
mbpoll2            mbpollctl          programs: options, choice of the work to do
     \              /
        mbpoll-core                   what both share: errors, formats, display
            |
libmodbuspp, popl                     protocol, connection, JSON files; option parsing
```

A layer only uses those below it. mbpoll-core knows neither program.

## Rules

- **No global variable.** The state belongs to an object. The only exception is the flag set by a signal.
- **No `exit()`** outside `main()`: a class throws an exception, `Program::run()` displays it and returns the exit code.
- **The streams are given to the classes.** They never use `std::cout` or `std::cerr` themselves: the tests read what they write, and the standard output only receives results.
- **Parsing, work and display are separate.** The class that reads the registers does not know how they are displayed.
- **An interface only when there are two implementations**, or one more for the tests. No class written in advance for a future need.
- What depends on the system is in one class per subject, with one source file per system, and no `#ifdef` elsewhere.

## Classes

| Class | Directory | Role | State |
|---|---|---|---|
| `Program` | `src/core` | Common options, errors, exit code. Base class of both programs | done |
| `SyntaxError` | `src/core` | Wrong command line | done |
| `DataType` | `src/core` | Choice of a type (`int16`, `float`, `int64`...), its display and its parsing. `Modbus::Data` converts the registers. | done |
| `ValueOptions`, `Values` | `src/core` | Options `-a -r -c -t -B -0`, what they choose, and the display of the values | done |
| `Registry` | `src/core` | Numbers and files of the running instances | done |
| `LockFile` | `src/core` | File that a single program can have, released even if it is killed | done |
| `LocalSocket` | `src/core` | Socket between two programs of the computer, that never waits | done |
| `MessageSocket` | `src/core` | JSON messages on a `LocalSocket`, one per line, for both ends | done |
| `Mbpoll2` | `src/mbpoll2` | Starts the master, the server or the router | done |
| `MasterOptions` | `src/mbpoll2` | Options of the master: checks them and gives a `Settings` | done |
| `Settings` | `src/mbpoll2` | What to do: a plain structure, without parsing | done |
| `Poller` | `src/mbpoll2` | Reads and writes as a master, with the polling loop | done |
| `TextOutput` | `src/mbpoll2` | Display of the values and of the messages | done |
| `ServiceOptions` | `src/mbpoll2` | Options of the servers and routers: checks them and gives a `ServiceSettings` | done |
| `Service` | `src/mbpoll2` | Server or router in service: its loop, its events and its errors | done |
| `Configuration` | `src/mbpoll2` | JSON object in use: changes it and saves it. libmodbuspp checks it. | done |
| `ControlServer` | `src/mbpoll2` | Receives the requests of mbpollctl, without ever delaying the Modbus clients | done |
| `ServiceControl` | `src/mbpoll2` | Gives a number to the service, and executes these requests | done |
| `SlaveAccess` | `src/mbpoll2` | Reads and writes a slave between two requests of the Modbus clients | done |
| `Daemon` | `src/mbpoll2` | Background process: `fork()` on Linux and macOS, the program started again on Windows. Gives the number, or the reason of the failure, to the first process. | done |
| `Log` | `src/mbpoll2` | Log on the standard error or in a file, whose size may be limited. Used by several threads | done |
| `Mbpollctl` | `src/mbpollctl` | Finds the command, which is a `Program` by itself | done |
| `Command` | `src/mbpollctl` | Base class of the commands for one instance: `ReadCommand`, `StopCommand`... | done |
| `ControlClient` | `src/mbpollctl` | Sends a request to an instance, and waits for the reply | done |

Some simple functions do not need a class: `core/number.h` reads the numbers and the lists such as `32,33,36:40`, `core/files.h` has the few functions on files and time that depend on the system, `mbpoll2/batch.h` groups the references read by the same request, and `mbpoll2/stop-signal.h` tells when the program must end, with one source file per system.

Planned, to be adjusted when they are written:

| Class | Role | Version |
|---|---|---|
| `Output` | Interface of `TextOutput`, `JsonOutput` and `CsvOutput` | alpha.3 |

## Control of the instances

`mbpollctl` never touches the objects of `mbpoll2`: it sends [messages](control-protocol.md). `Service` runs the loop of the server; between two calls of `Modbus::Server::poll()`, it lets `ServiceControl` execute the requests, in the same thread. So no lock is needed, and a request never sees a half-written value. In return, nothing there may wait, except for the answer of a slave behind a router.

## Tests

Each class has its test in `tests/`, written with `check.h`. The tests need no hardware: a Modbus server runs in the test, or at the other end of a pseudo-terminal. In `test-poller`, `fake-rts-gpio.cpp` replaces the GPIO line of libmodbuspp and records its levels.

`test-mbpollctl` runs servers, routers and commands in the same program, and `test-instances.sh` uses the real programs, one of which is killed. `test-background.cmake` starts them in the background, on the three systems. `ctest` gives each test its own `MBPOLL_STATE_DIR`: never use the directory of the user.

`tests/compare-with-mbpoll1` runs the same commands with mbpoll 1 and mbpoll2, and compares the values, the errors, what is written in the slave and the exit codes. It is one of the tests with `-DMBPOLL1=/usr/bin/mbpoll` (Linux and macOS). Add a command to it with each option of mbpoll 1 that changes.
