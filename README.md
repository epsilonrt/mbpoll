# mbpoll 2

Copyright © 2015-2026 Pascal JEAN, All rights reserved.

> **Version 2 is under development: there is nothing to install yet.** For the stable version, see [mbpoll 1](https://github.com/epsilonrt/mbpoll/tree/master).

---

## Abstract

<a href="https://modbus.org/">
  <img src="doc/modbus.png" alt="Modbus Logo" align="right" valign="top">
</a>

mbpoll 2 is a command line utility to communicate with Modbus devices (RTU or TCP), on Linux, macOS and Windows. It keeps the command line of mbpoll 1, and will also:

- run Modbus servers and routers described by JSON files
- control them while they run, with `mbpollctl`
- read and write 64-bit values
- write its output in JSON or CSV

It is built on [libmodbuspp](https://github.com/epsilonrt/libmodbuspp).

The [roadmap](ROADMAP.md) gives the content, the dates and the differences from mbpoll 1. The first stable release is planned for 1 July 2027. It will install next to mbpoll 1, under the name `mbpoll2`.

> **Note:** mbpoll's output syntax and command line option syntax is similar to the original modpoll command line program published by proconX. However mbpoll is a completely independent project and based on different source code than the original modpoll program. mbpoll is distributed under the GPL license, but the original modpoll program is not covered by the GPL license.

## Contributing

Ideas, tests and pull requests are welcome. We especially need [testers for the platforms we do not have](ROADMAP.md#platforms).

Please read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting. Pull requests for version 2 must target the `v2-dev` branch.

## License

mbpoll is free software licensed under the [GNU General Public License v3.0](COPYING).
