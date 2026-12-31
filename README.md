# mbpoll

Copyright © 2015-2026 Pascal JEAN, All rights reserved.

[![Latest release of mbpoll 1](https://img.shields.io/github/v/release/epsilonrt/mbpoll?filter=v1.*)](https://github.com/epsilonrt/mbpoll/releases)
[![Build Linux](https://github.com/epsilonrt/mbpoll/actions/workflows/ci_build_linux.yml/badge.svg)](https://github.com/epsilonrt/mbpoll/actions/workflows/ci_build_linux.yml)
[![Build Windows](https://github.com/epsilonrt/mbpoll/actions/workflows/ci_build_windows.yml/badge.svg)](https://github.com/epsilonrt/mbpoll/actions/workflows/ci_build_windows.yml)
[![Build macOS](https://github.com/epsilonrt/mbpoll/actions/workflows/ci_build_macos.yml/badge.svg)](https://github.com/epsilonrt/mbpoll/actions/workflows/ci_build_macos.yml)

---

## Abstract

<a href="https://modbus.org/">
  <img src="doc/modbus.png" alt="Modbus Logo" align="right" valign="top">
</a>

mbpoll is a command line utility to communicate with ModBus slave (RTU or TCP).  
This is a multiplatform project, the compilation was tested on GNU Linux
x86, x86_64, armhf and arm64 (Armbian/Raspbian), Microsoft Windows, and macOS.  

> **mbpoll 2 is under development.** It keeps the same command line, and adds Modbus servers and routers, 64-bit values, and JSON or CSV output. The first stable release is planned for 1 July 2027, and will install next to mbpoll 1.
>
> Read the [roadmap](https://github.com/epsilonrt/mbpoll/blob/v2/ROADMAP.md), give your opinion in the [Discussions](https://github.com/epsilonrt/mbpoll/discussions), and help us [test the platforms we do not have](https://github.com/epsilonrt/mbpoll/blob/v2/ROADMAP.md#platforms).
>
> mbpoll 1 keeps receiving fixes, but no new features.

mbpoll can:

- read discrete inputs
- read and write binary outputs (*coil*)
- read input registers
- read and write output registers (*holding register*)

The reading and writing registers may be in decimal, hexadecimal or 
floating single precision.

> **Note:** mbpoll's output syntax and command line option syntax is similar to the original modpoll command line program published by proconX. However mbpoll is a completely independent project and based on different source code than the original modpoll program. mbpoll is distributed under the GPL license, but the original modpoll program is not covered by the GPL license.

## Quickstart guide

### Linux (Debian/Raspberry Pi OS)

The recommended way to install mbpoll on Debian and Raspberry Pi OS is via the APT repository from [epsilonrt.fr](http://apt.epsilonrt.fr) :

```sh
wget -O- https://apt.epsilonrt.fr/piduino-key.asc | sudo gpg --dearmor --yes --output /usr/share/keyrings/piduino-archive-keyring.gpg
echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/piduino-archive-keyring.gpg] http://apt.epsilonrt.fr $(lsb_release -c -s) piduino" | sudo tee /etc/apt/sources.list.d/piduino.list
sudo apt update
sudo apt install mbpoll
```

This repository provides `mbpoll` packages for `amd64` and `arm64` on `bookworm` and `trixie`, and for `armhf` on `bookworm` only (all Raspberry Pi models, including Pi 1 and Zero).

It does not support Ubuntu, which has its own `mbpoll` package since 22.04 (`sudo apt install mbpoll`): it is an older version, 1.4.11. For the latest one, use [Homebrew](#installation-using-brew-on-macos-and-linux) or [build from source](#build-from-source).

### Linux (Fedora, RHEL 10 and derivatives)

mbpoll is in the repository of Fedora, and in [EPEL](https://docs.fedoraproject.org/en-US/epel/) 10 for RHEL, Rocky and AlmaLinux:

```sh
sudo dnf install mbpoll
```

### Download pre-built binaries

You can also download pre-built installable binaries for Linux, macOS and Windows from the [Releases page](https://github.com/epsilonrt/mbpoll/releases).

For Linux, `.deb` packages are available for easy installation.
For macOS, see [below](#macos-package).
For Windows, an installer (`mbpoll-setup.exe`) is available.

### Windows installer: SmartScreen warning

mbpoll is an open source project and the Windows installer is **not signed** with a commercial certificate. As a result, Windows and Microsoft Edge may display a warning when downloading or running the installer:

- Edge may block the download and require you to force it.
- Windows Defender SmartScreen may show a warning page and ask you to confirm before installing.

This is normal for open source projects. You can safely bypass these warnings by clicking "More info" then "Run anyway". For more details, see the [documentation](README-WINDOWS.md).

### macOS package

`mbpoll_X.Y.Z_macos_universal.pkg` is for Intel and Apple Silicon Macs, macOS 11 or later. Nothing else is needed: libmodbus is included. It installs mbpoll and its manual page in `/usr/local`; the `.tar.gz` archive contains the same files.

This package is **neither signed nor notarized** by Apple: macOS blocks it when it is opened from the Finder. Allow it in System Settings > Privacy & Security, or install it from a terminal:

        $ sudo installer -pkg mbpoll_X.Y.Z_macos_universal.pkg -target /

On an Intel Mac, Homebrew also uses `/usr/local`: do not install mbpoll both ways.

macOS cannot remove a package. To uninstall it:

        $ pkgutil --only-files --files fr.epsilonrt.mbpoll | sed 's|^|/|' | tr '\n' '\0' | sudo xargs -0 rm
        $ sudo pkgutil --forget fr.epsilonrt.mbpoll

## Installation using Brew on macOS and Linux
Using [Homebrew](https://github.com/Homebrew/brew) to install mbpoll and its dependencies using:

`brew install mbpoll`

## Build from source

For example, for a debian system:

* Install [libmodbus](https://github.com/stephane/libmodbus.git) (Version >= 3.1.7) :

        $ sudo apt-get install build-essential libtool git-core autoconf automake
        $ git clone --branch v3.1.11 https://github.com/stephane/libmodbus.git
        $ cd libmodbus
        $ ./autogen.sh
        $ ./configure
        $ make
        $ sudo make install

You can also install it with `apt` if the version of libmodbus is greater than or equal to 3.1.7.
For example to query a debian system:

    $ apt-cache show libmodbus-dev

* Install [piduino](https://github.com/epsilonrt/piduino/tree/dev) **only if you want to manage the RS485 with a GPIO signal**:

        $ sudo apt-get install cmake libcppdb-dev pkg-config libsqlite3-dev sqlite3 libudev-dev
        $ git clone https://github.com/epsilonrt/piduino.git
        $ cd piduino 
        $ git checkout dev
        $ mkdir build
        $ cd build
        $ cmake ..
        $ make
        $ sudo make install
    
* Get mbpoll and generate its Makefile with cmake:

        $ sudo apt-get install cmake pkg-config
        $ git clone https://github.com/epsilonrt/mbpoll.git
        $ cd mbpoll
        $ mkdir build
        $ cd build
        $ cmake ..

* Compile and install mbpoll:

        $ make
        $ sudo make install
        $ sudo ldconfig

If you prefer, you can in the place of direct compilation create a package and install it:

        $ make package
        $ sudo dpkg -i *.deb

In some cases, when installing pkg-config for the first time, it may be necessary to set the `PKG_CONFIG_PATH` environment variable before running cmake, so that `pkg_check_modules` can find libmodbus in `/usr/local/lib/`. This can be done with the following command: `export PKG_CONFIG_PATH=/usr/local/lib/pkgconfig:$PKG_CONFIG_PATH`. Make sure to adjust the path if your pkgconfig directory is located elsewhere.

That's all !

For Windows, you can follow the instructions in the [README-WINDOWS.md](README-WINDOWS.md) file.

## Shell completion

On Unix systems, the completion of the options is installed for bash and zsh: type `mbpoll -` then <kbd>Tab</kbd>. It is loaded by the `bash-completion` package, or by `compinit` in zsh. To install it by hand, copy [contrib/mbpoll.bash](contrib/mbpoll.bash) to `/usr/share/bash-completion/completions`, or [contrib/_mbpoll](contrib/_mbpoll) to a directory of the `$fpath` of zsh.

## Examples

The following command is used to read the input registers 1 and 2 of the
slave at address 33 connected through RTU /dev/ttyUSB2 (38400 Bd)

        $ mbpoll -a 33 -b 38400 -t 3 -r 1 -c 2 /dev/ttyUSB2
        
        mbpoll 1.5 -  Modbus® Master Simulator
        Copyright (c) 2015-2023 Pascal JEAN, https://github.com/epsilonrt/mbpoll
        This program comes with ABSOLUTELY NO WARRANTY.
        This is free software, and you are welcome to redistribute it
        under certain conditions; type 'mbpoll -w' for details.

        Protocol configuration: Modbus RTU
        Slave configuration...: address = [33]
                                start reference = 1, count = 2
        Communication.........: /dev/ttyUSB2, 38400-8E1 
                                t/o 1.00 s, poll rate 1000 ms
        Data type.............: 16-bit register, input register table

        -- Polling slave 33... Ctrl-C to stop)
        [1]: 	9997
        [2]: 	10034
        -- Polling slave 33... Ctrl-C to stop)
        [1]: 	10007
        [2]: 	10034
        -- Polling slave 33... Ctrl-C to stop)
        [1]: 	10007
        [2]: 	10034
        -- Polling slave 33... Ctrl-C to stop)
        [1]: 	10007
        [2]: 	10034
        ^C--- /dev/ttyUSB2 poll statistics ---
        4 frames transmitted, 4 received, 0 errors, 0.0% frame loss

        everything was closed.
        Have a nice day !

## Help

A complete help is available with the -h option.  
On Unix systems, a man page is also available: `man mbpoll`

    usage : mbpoll [ options ] device|host [ writevalues... ] [ options ]

    ModBus(R) Master Simulator.
     Allows to read and write in ModBus slave registers connected by
     serial (RTU only) or TCP.

    Arguments :
      device        Serial port when using ModBus RTU protocol
                      COM1, COM2 ...              on Windows
                      /dev/ttyS0, /dev/ttyS1 ...  on Linux
                      /dev/ser1, /dev/ser2 ...    on QNX
      host          Host name or dotted IP address when using ModBus/TCP protocol
      writevalues   List of values to be written, from the reference given by -r.
                    If none specified (default) mbpoll reads data.
                    If negative numbers are provided, it will precede the list of
                    data to be written by two dashes ('--'). for example :
                    mbpoll -t4:int /dev/ttyUSB0 -- 123 -1568 8974 -12
    General options :
      -m #          mode (rtu or tcp, TCP is default)
                    Without -m, a name that contains com, tty or ser is a serial
                    port: give -m tcp for a host such as server1, and -m rtu for a
                    port such as /dev/cu.usbmodem1
      -a #          Slave address (1-255 for rtu, 0-255 for tcp, 1 is default)
                    for reading, it is possible to give an address list
                    separated by commas or colons, for example :
                    -a 32,33,34,36:40 read [32,33,34,36,37,38,39,40]
                    248 to 255 need -Q, as 0 for rtu: it writes to all the slaves,
                    without any response (broadcast)
      -r #          Start reference (1 is default)
                    for reading, it is possible to give a reference list
                    separated by commas or colons
                    The first reference is 1: -r 10 is the address 9 of the ModBus
                    protocol. If the manual of your device gives addresses that
                    start at 0, add -0
      -c #          Number of values to read (1-125, 1 is default)
                    62 at most for 32-bit values, ignored with a list of references
      -u            Read the description of the type, the current status, and other
                    information specific to a remote device (RTU only)
      -t 0          Discrete output (coil) data type (binary 0 or 1)
      -t 1          Discrete input data type (binary 0 or 1)
      -t 3          16-bit input register data type
      -t 3:int16    16-bit input register data type with signed int display
      -t 3:hex      16-bit input register data type with hex display
      -t 3:string   16-bit input register data type with string (char) display
      -t 3:int      32-bit integer data type in input register table
      -t 3:float    32-bit float data type in input register table
      -t 4          16-bit output (holding) register data type (default)
      -t 4:int16    16-bit output (holding) register data type with signed int display
      -t 4:hex      16-bit output (holding) register data type with hex display
      -t 4:string   16-bit output (holding) register data type with string (char) display
      -t 4:int      32-bit integer data type in output (holding) register table
      -t 4:float    32-bit float data type in output (holding) register table
      -0            First reference is 0 (PDU addressing) instead of 1
      -W            Use function 16 (0x10) to write a single register, not 6
      -B            Big endian word order for 32-bit integer and float
      -1            Poll only once, otherwise every poll rate interval
      -l #          Poll rate in ms (100 or more, 1000 is default)
      -o #          Time-out in seconds (0.01 - 10.00, 1.00 s is default)
      -q            Quiet mode.  Minimum output only
      -x            Print address (reference) in hexadecimal format
      -Q            Enable MAX_SLAVE quirk (accept the slave addresses 0 to 255)
      -X            Enable REPLY_TO_BROADCAST quirk (expect a response to a write
                    request to the address 0)
    Options for ModBus / TCP :
      -p #          TCP port number (502 is default)
    Options for ModBus RTU :
      -b #          Baudrate (1200-921600, 19200 is default)
      -d #          Databits (7 or 8, 8 for RTU)
      -s #          Stopbits (1 or 2, 1 is default)
      -P #          Parity (none, even, odd, even is default)
                    ModBus requires 2 stop bits without parity (-P none -s 2). Many
                    devices use only one: -P none alone gives 1 stop bit
      -R            RS-485 mode (/RTS on (0) after sending)
      -F            RS-485 mode (/RTS on (0) when sending)

      -h            Print this help summary page
      -V            Print version and exit
      -w            Print the warranty and exit
      -v            Verbose mode.  Causes mbpoll to print debugging messages about
                    its progress.  This is helpful in debugging connection...

## Contributing

Pull requests are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting.  
Fixes of mbpoll 1 must target the `dev` branch — `master` is reserved for stable releases only. New features go to mbpoll 2, in the `v2-dev` branch.

## License

mbpoll is free software licensed under the [GNU General Public License v3.0](COPYING).
