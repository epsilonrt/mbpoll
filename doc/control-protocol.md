# Control protocol

`mbpollctl` talks to the running servers and routers with the messages described here. Another program can use them too. This is **version 1**; it may still change until the beta of mbpoll 2.

## Connection

Each running server or router has a number, from 1, and a local socket (`AF_UNIX`, stream) named `N.sock`, in the directory of the user:

| System | Directory |
|---|---|
| Linux | `$XDG_STATE_HOME/mbpoll`, or `~/.local/state/mbpoll` |
| macOS | `~/Library/Application Support/mbpoll` |
| Windows | `%LOCALAPPDATA%\mbpoll` |

The variable `MBPOLL_STATE_DIR` replaces it. Only this user can connect; no network port is opened. The file `N.lock` is locked as long as the program runs: a socket without this lock belongs to a program that was killed.

## Messages

A message is a JSON object on one line, in UTF-8, that ends with a line feed. Its size is limited to 1 MiB. The client sends a request and receives one reply; it may then send others on the same connection. The connection is closed after 5 seconds without a complete request, and after a line that is not a JSON object.

Each request has the members `version` (1) and `command`, and those of the command. Each reply has `version` and `ok`. If `ok` is false, `error` gives the reason in English.

```json
{"version": 1, "command": "read", "slave": 10, "table": "holding-register", "address": 0, "count": 2}
{"version": 1, "ok": true, "values": [101, 102]}
{"version": 1, "ok": false, "error": "there is no slave 10"}
```

The requests are executed between those of the Modbus clients. On a router, a reply may take as long as the slave that is being asked: wait for at least two response time-outs.

## Commands

### status

Reply: `number`, `pid`, `program` (version of mbpoll2), `type` (`server` or `router`), `file`, `name` (of the object in the file, may be empty), `start` (seconds since 1970), `log` (empty for the standard error), `link`, `slaves` (list of addresses), `lost-links` (list of names), `clients` (TCP only), `requests` and `failed-requests` (since the start). A router adds `masters`: a list of objects with `name`, `link` and `slaves`. `link` is a text to display.

### read

Members: `slave`, `table`, `address` and `count`.

- `table` is `coil`, `discrete-input`, `input-register` or `holding-register`.
- `address` is that of the Modbus protocol: the first one is 0.
- `count` is a number of registers (125 at most) or of bits (2000 at most).

Reply: `values`, a list of numbers from 0 to 65535, or of 0 and 1 for bits. The registers are not converted: the client joins those of the 32 and 64-bit values.

A router asks the slave itself, even for the registers that are not in its blocks.

### write

Members: `slave`, `table`, `address` and `values`. In a server, all the tables can be written, and either all the values are written or none. In a slave behind a router, only the coils and the holding registers.

The values written in a server are lost when it restarts.

### config

Without any other member, only gives the configuration. Otherwise:

- `text`: new configuration, the content of a JSON file, and `name`, that of the object in this text, which is not needed if there is only one;
- `set`: list of texts such as `response-timeout=1000`, `rtu.rts=down` or `masters.0.settings=9600E1`, applied in this order;
- `save`: true to write the configuration in the file of the server. The previous file is kept, with the extension `.bak`.

The new configuration is checked, then the link is closed and opened again. If it cannot be opened, the previous configuration comes back, and the reply is an error.

Reply: `text` (configuration in use), `file` and `warnings` (list of texts, for example the unknown keys).

### restart

Reads the file again, and opens the link again. A configuration that was not saved is lost. Reply: `warnings`.

### stop

The reply comes before the end of the program. It has ended when `N.lock` is no longer locked.
