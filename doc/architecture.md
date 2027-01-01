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
| `Mbpoll2` | `src/mbpoll2` | Starts the master, the server or the router | done |
| `MasterOptions` | `src/mbpoll2` | Options of the master: checks them and gives a `Settings` | done |
| `Settings` | `src/mbpoll2` | What to do: a plain structure, without parsing | done |
| `Poller` | `src/mbpoll2` | Reads and writes as a master, with the polling loop | done |
| `TextOutput` | `src/mbpoll2` | Display of the values and of the messages | done |
| `ServiceOptions` | `src/mbpoll2` | Options of the servers and routers: checks them and gives a `ServiceSettings` | done |
| `Service` | `src/mbpoll2` | Server or router in service: its loop, its events and its errors | foreground |
| `Log` | `src/mbpoll2` | Log on the standard error or in a file, used by several threads | done |
| `Mbpollctl` | `src/mbpollctl` | Commands of mbpollctl | started |

Some simple functions do not need a class: `core/number.h` reads the numbers and the lists such as `32,33,36:40`, `mbpoll2/batch.h` groups the references read by the same request, and `mbpoll2/stop-signal.h` tells when the program must end, with one source file per system.

Planned, to be adjusted when they are written:

| Class | Role | Version |
|---|---|---|
| `Output` | Interface of `TextOutput`, `JsonOutput` and `CsvOutput` | alpha.3 |
| `Daemon` | Background process, and the size of its log | alpha.2 |
| `Registry` | Numbers and files of the running instances | alpha.2 |
| `ControlServer`, `ControlClient` | Both ends of the local socket, and their messages | alpha.2 |

## Tests

Each class has its test in `tests/`, written with `check.h`. The tests need no hardware: a Modbus server runs in the test, or at the other end of a pseudo-terminal. In `test-poller`, `fake-rts-gpio.cpp` replaces the GPIO line of libmodbuspp and records its levels.

`tests/compare-with-mbpoll1` runs the same commands with mbpoll 1 and mbpoll2, and compares the values, the errors, what is written in the slave and the exit codes. It is one of the tests with `-DMBPOLL1=/usr/bin/mbpoll` (Linux and macOS). Add a command to it with each option of mbpoll 1 that changes.
