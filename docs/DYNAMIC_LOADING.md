# Dynamic loading

`dynload.c/.h` loads a plug-and-play node module from a shared
library at runtime and registers it on the [node bus](PROTOCOLS.md).
Until this slice, an unknown module could join by descriptor
(#251) only if its code was already linked into the process; now
the code itself can arrive after startup, CAN-bus style: present
a self-describing descriptor, get admitted or rejected
fail-closed, exchange frames by message ID, and unplug cleanly.

## Plugin ABI (version 1)

The library exports one symbol:

```c
const DynLoadPlugin* agi_dynload_plugin_entry(void);
```

It returns a pointer to a static `DynLoadPlugin` carrying the ABI
version, a `NodeBusDescriptor`, and optional `init`/`shutdown`
callbacks. `init` runs before registration and receives a
versioned host API table whose `publish` is `node_bus_publish` —
a plugin sends only the message IDs its descriptor declared, as
its own node name. The descriptor transport must be
`NODE_BUS_TRANSPORT_IN_PROCESS`: loaded code is in-process by
definition, and hardware transports stay behind the one legacy
bridge module, never inside a plugin.

## Load and unload ordering

Load: validate the path, open the library
(`dlopen`/`LoadLibraryA`), resolve the entry point, check the ABI
major and struct size, reject duplicate paths and node names, run
`init`, then register on the bus. Any failure leaves no node
registered and no library mapped, with the reason recorded in
`DynLoadStats`; a bus rejection is preserved in
`last_node_bus_result`.

Unload is the mirror image, in the only safe order: unregister
the node first (so no handler pointer is reachable), then run
`shutdown`, then close the library. If the close itself fails,
the entry is retained with `registered == 0` and a later unload
retries only the close.

## Trust boundary — read before wiring a caller

Loading a library executes its constructors and entry point with
full process privileges. This layer is **not** a sandbox, **not**
signature verification, and **not** authentication. What it does
enforce:

- the caller names an explicit path containing a directory
  component — a bare filename rejects, so no platform loader
  search path is ever consulted implicitly;
- no directory scanning and no auto-load: nothing loads unless a
  caller asks for that exact path;
- at most 16 plugins, duplicates rejected, every attempt counted.

There is **no production caller yet**. Wiring loading to a CLI
command, a config file, or RSI proposals is a later slice that
must go through the agency gateway's permission path; the
descriptor a plugin presents is a declaration, not proof.

## Verification

`tests/test_dynload.c` builds a real fixture shared library
(`tests/dynload_plugin_fixture.c`, linking no AGI code) and
proves: fail-closed admission (bare name, missing file, non-plugin
file, duplicate), a loaded node discovered and producing on the
bus, a ping/pong frame exchange through the host API, clean
unload (node gone, publish finds no receiver), and reload of the
same library. Windows compiles the `LoadLibraryA` path through
`build.bat`; the fixture test itself runs on POSIX CI.
