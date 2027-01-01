# mbpoll 2 roadmap

mbpoll 2 keeps the command line of mbpoll 1, and adds Modbus servers and routers. It is built on [libmodbuspp](https://github.com/epsilonrt/libmodbuspp) and developed in public: your ideas and your tests are welcome.

- **First stable release: 1 July 2027.**
- It installs next to mbpoll 1, under the name `mbpoll2`. Your scripts keep using `mbpoll`.
- Around 1 January 2028, version 2 takes the name `mbpoll`.

The dates are targets. If the work is late, features move to 2.1; compatibility with mbpoll 1 does not.

## Goals of 2.0

1. **Do everything mbpoll 1 does as a master**, with the same options and the same values displayed. The few differences are [listed below](#differences-from-mbpoll-1).
2. **Run a Modbus server or router** described by a JSON file, in the background or in the foreground, with a log.
3. **Control the running servers and routers** with a separate tool, `mbpollctl`, used the same way on Linux, macOS and Windows.
4. **Answer the most frequent requests**: 64-bit values, JSON and CSV output, number of polls, RTU over TCP, other function codes.
5. **Be simple to install**: libmodbuspp and libmodbus are included in our packages.

## Milestones

| Target | Version | Content |
|---|---|---|
| Done | – | Branches, public project, first build on every platform |
| Done, 1 Jan 2027 | 2.0.0-alpha.1 | Master equivalent to mbpoll 1, 64-bit values, number of polls |
| 22 Mar 2027 | 2.0.0-alpha.2 | Server, router, log, `mbpollctl` |
| 26 Apr 2027 | 2.0.0-alpha.3 | JSON and CSV output, RTU over TCP, other function codes |
| 17 May 2027 | 2.0.0-beta.1 | Features and options are frozen; documentation and migration guide |
| 14 Jun 2027 | 2.0.0-rc.1 | Fixes only |
| **1 Jul 2027** | **2.0.0** | Stable release |
| 1 Jan 2028 | 2.x | Version 2 becomes `mbpoll` |

Alphas are for testing: their new options and formats may still change. Do not use them in production.

## Command line

The syntax may change until the beta. Comments are welcome.

### Master

The options of mbpoll 1 are kept, and each one also gets a long name. New ones:

| Option | Purpose | Requests |
|---|---|---|
| `-t 4:int64`, `:uint64`, `:double` | 64-bit values, also with `-t 3` | [#23](https://github.com/epsilonrt/mbpoll/issues/23), [#26](https://github.com/epsilonrt/mbpoll/issues/26) |
| `-N #` | Stop after this number of polls | [#97](https://github.com/epsilonrt/mbpoll/issues/97) |
| `-O json`, `-O csv` | Output for another program | [#70](https://github.com/epsilonrt/mbpoll/issues/70) |
| `-m rtu-tcp` | RTU frames over TCP | [#83](https://github.com/epsilonrt/mbpoll/issues/83) |
| `--function # -- bytes` | Any function code, response in hexadecimal | [#36](https://github.com/epsilonrt/mbpoll/issues/36) |

The word order of 32-bit and 64-bit values will also be right on big-endian processors ([#27](https://github.com/epsilonrt/mbpoll/issues/27)).

### Server and router

```sh
mbpoll2 -S server.json      # server
mbpoll2 -G router.json      # router
mbpoll2 -S server.json -f   # stay in the foreground, for systemd for example
```

The files use the [JSON format of libmodbuspp](https://github.com/epsilonrt/libmodbuspp/blob/master/doc/modbuspp_json.md). Without `-f`, the command returns once the port is open and displays the number of the instance; its log is limited to 1 MB, and `mbpollctl log` displays it. An example of [systemd unit](contrib/mbpoll2@.service) is provided. `--log-file` and `--log-level` (error, warning, info, debug) set the log. The direction of a RS-485 driver is given by the keys `rts` and `rts-gpio` of the file.

### mbpollctl

```sh
mbpollctl list                              # running servers and routers
mbpollctl status 1
mbpollctl read 1 -a 10 -t 4:float -r 1 -c 4
mbpollctl write 1 -a 10 -t 3 -r 1 -- 123    # also discrete inputs and input registers
mbpollctl config 1                          # configuration in use
mbpollctl config 1 --load new.json          # check the file, then use it
mbpollctl config 1 --set response-timeout=1000 --save
mbpollctl restart 1                         # read the file again
mbpollctl stop 1
mbpollctl log 1 -f
```

`mbpollctl` only talks to the instances of the same user on the same computer. No network port is opened for it. The values written in a server, and a configuration that is not saved, are lost when it restarts: the JSON file decides. Other programs can use the same [messages](doc/control-protocol.md).

## Differences from mbpoll 1

- The settings and messages go to the standard error. The standard output only contains the values read.
- `-P none` alone means 2 stop bits, as the Modbus specification requires. Add `-s 1` for the devices that use only one.
- Without `-m`, only `COMn`, `/dev/...` and existing files are serial ports. `server1` or `plc.example.com` are now hosts.
- `-c` is refused, with a message, when it is too large for the data type or given with a list of references.
- `-d 7` is refused: 7 data bits are only for Modbus ASCII, which is not supported.
- `-V` displays the whole version, `2.0.0` or `2.0.0-alpha.1`. mbpoll 1 writes `1.5-10` for 1.5.10.
- A number followed by other characters is refused: mbpoll 1 writes 12 for `12.5`.
- `-R` and `-F` cannot be used together. mbpoll 1 uses the last one.
- The exit code is 1 when `-u` fails. It is 0 with mbpoll 1.
- The line `-- Polling slave` is a message, on the standard error. With several slaves, it goes to the standard output with the values, which have no meaning without it.
- `-R` and `-F` followed by a number: it is that of the line of `/dev/gpiochip0`, on all boards, and `-R1:7` is the line 7 of `/dev/gpiochip1`. mbpoll 1 uses the iNo numbers of piduino: `-R11` of mbpoll 1 is `-R7` on a Raspberry Pi (GPIO7). Neither piduino nor setuid root is needed any more, but the user must be in the group of `/dev/gpiochip*`. Linux only. The manual page explains how to find the number.
- `-F` followed by a number gives a low level when sending, as `-F` alone. mbpoll 1.5.10 and earlier give a high level with both `-R` and `-F`: replace `-F` by `-R` if your driver sends with a high level.
- The support of ChipIo (`-i`, `-n`), which needs a special build, is removed. It remains in mbpoll 1.

Any other difference is a bug: please [report it](https://github.com/epsilonrt/mbpoll/issues).

## Platforms

Each release is tested on a real RS-485 line with Debian (amd64), Raspberry Pi (arm64 and armhf), macOS (Intel) and Windows (x64). The direction of the RS-485 line driven by RTS, or by a GPIO pin, is tested on Raspberry Pi 4 and 5.

**We need testers for the platforms we do not have:**

- Mac with Apple Silicon and a serial adapter
- Windows on ARM64
- FreeBSD
- Alpine, Fedora, RHEL and derivatives
- big-endian processors

The command `cmake -P tests/try-mbpoll2.cmake`, in the directory of the sources, builds mbpoll2, runs its tests and writes a report to paste in an issue. It needs no Modbus device: see the [README](README.md#test-your-platform).

Windows 10 version 1803 or later will be required for `mbpollctl`.

## After 2.0

- Display the bits of a register ([#93](https://github.com/epsilonrt/mbpoll/issues/93))
- Start with the system on Windows and macOS
- Your ideas

Not planned: Modbus ASCII.

## mbpoll 1

mbpoll 1 stays on the `master` branch and keeps receiving fixes, but no new features. When version 2 takes the name `mbpoll`, version 1 moves to a `v1` branch. We plan to keep fixing it for 12 more months.

## Take part

- **Progress**: [public project](https://github.com/users/epsilonrt/projects/9)
- **Ideas and opinions**: [Discussions](https://github.com/epsilonrt/mbpoll/discussions)
- **Bugs and test reports**: [Issues](https://github.com/epsilonrt/mbpoll/issues)
- **Code**: pull requests to the `v2-dev` branch, see [CONTRIBUTING.md](CONTRIBUTING.md)

What concerns the protocol, the connection or the JSON files belongs to [libmodbuspp](https://github.com/epsilonrt/libmodbuspp); mbpoll 2 contains the command line, the display, the log and the control of the instances.
