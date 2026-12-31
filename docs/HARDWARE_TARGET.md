# Hardware targets: profiles and honest capability states

Status: **implemented, unit-tested, no production caller yet**
(`hardware_target.c/.h`, lane AD, base `b2fc198`).

The first real hardware target (board/package) is still an open owner
question — see the open questions in
[INTERCONNECT_ARCHITECTURE.md](INTERCONNECT_ARCHITECTURE.md) — and no
L1 hardware backend exists: PCIe/CXL/UCIe are labels over a software
fabric, Ethernet is a UDP provider, and the legacy bridge registers
only a software loopback. This slice does not choose a target. It
makes the current state explicit and machine-checkable so the choice,
when made, lands as evidence rather than prose.

## What exists

- **Named profiles** for the arch/OS combinations AGI is built for
  today (`x86_64-posix`, `x86_64-windows`, `aarch64-posix`,
  `aarch64-windows`, `x86-posix`, `arm-posix`), each with pointer
  width and endianness (`-1` where the profile does not fix it).
- **Host probe** (`hardware_target_current`) built on `arch.c`, the
  one place that answers "what machine is this?": measured arch, OS
  family, pointer width and endianness, named `host`.
- **Per-transport capability states** — `UNAVAILABLE`, `SOFTWARE`,
  `MEASURED` — for local bus, Ethernet/UDP, PCIe, CXL, UCIe and the
  legacy bridge. Today every profile reports local bus, Ethernet/UDP
  and legacy-bridge loopback as `SOFTWARE`, PCIe/CXL/UCIe as
  `UNAVAILABLE`, and nothing anywhere as `MEASURED`.
- **Requirement checks** (`hardware_target_unmet`): bitmasks of
  transports required at least in software, or measured on hardware;
  returns the unmet mask. Invalid bits and NULL targets fail closed.
- **Host match** (`hardware_target_matches_host`): whether a profile
  describes the build host. This is not evidence the binary was run
  on that hardware.

## Rules

- A provider label is not evidence of standards compliance, and a
  `SOFTWARE` state is not the hardware the transport name suggests.
- A profile may report `MEASURED` only with evidence from named
  hardware; until then the state exists so the claim has somewhere
  honest to go.
- Unknown target names are rejected, never nearest-matched.

## Not claimed

No board/package target chosen, no PCIe/CXL/UCIe device path, no
legacy-bridge driver, no measured performance, no production caller.
Wiring the host probe into `doctor`/`status` and anchoring L1 backend
order on a chosen target are later slices.
