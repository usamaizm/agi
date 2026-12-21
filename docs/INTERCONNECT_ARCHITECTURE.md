# AGI interconnect architecture: UCIe + CAN, reconciled

Status: **design of record**. Direction: Usama, 2026-12-20 voice call.
Baseline: `main` `9baadb5` after PR #251 (CAN-bus plug-and-play
`node_bus` with legacy bridge, landed 2026-12-20). Stock registry:
269/269 declared modules with real fail-closed handlers (#245).
Labels below distinguish landed, staged, and future work; node code
still links in (no dynamic loading) and stock startup registers no
nodes yet.

## The answer in one paragraph

Both — because they are not competitors and neither replaces the other.
**UCIe / PCIe / CXL / Ethernet are the standards-based transport backbone**
(how bytes and coherent memory move between dies, devices, and machines).
**CAN is the inspiration for the logical module layer** (how software
modules discover each other, declare what they send/receive, join and leave
ad hoc, and arbitrate by message ID). We do not invent a new wire protocol,
and we do not implement CAN-the-automotive-bus as hardware. Standards and
protocols carry the traffic; CAN-style semantics govern membership. One
legacy bridge module fronts old transports; no legacy code lives inside
the modules it serves.

"Canvas" in earlier discussion = CAN bus (transcription). There is no
separate "canvas" system.

## Layer model

```
┌─────────────────────────────────────────────────────────────────┐
│ L4  Cognition / agency / goals        (the mind; bus client)    │
├─────────────────────────────────────────────────────────────────┤
│ L3  Logical module bus — CAN-inspired                           │
│     self-describing descriptors · discovery · join/leave        │
│     message-ID addressing · lowest-ID arbitration               │
│     fail-closed admission · unknown = rejected + recorded       │
│     (node_bus.c landed #251; kernel ports/mailboxes underneath) │
├─────────────────────────────────────────────────────────────────┤
│ L2  Interconnect provider registry — capability-driven          │
│     providers advertise transport class + capabilities;         │
│     callers state requirements; selection by capability,        │
│     never by vendor/architecture  (interconnect.c/.h, PR #85)   │
├──────────────┬──────────────┬──────────────┬────────────────────┤
│ L1a UCIe     │ L1b PCIe     │ L1c CXL      │ L1d Ethernet       │
│ die-to-die   │ device I/O   │ coherent     │ package/machine/   │
│ in-package   │ transactions │ memory/dev.  │ rack/cluster       │
│ chiplet link │              │ protocols    │ scale-out          │
├──────────────┴──────────────┴──────────────┴────────────────────┤
│ L0  Legacy bridge (ONE module)                                  │
│     ISA · SCSI · serial · PS/2 · PATA · SATA backends inside    │
│     the bridge only; safe probe/identify; wire ⇄ bus frames    │
└─────────────────────────────────────────────────────────────────┘
```

Key properties:

- **L1 transports are peers, not a serial stack.** UCIe can carry
  supported PCIe or CXL protocols in-package; PCIe is conventional device
  connectivity; CXL adds coherent memory/device semantics over appropriate
  links; Ethernet is the scale-out path between packages and machines.
  This is exactly the framing already in `docs/HARDWARE_FABRIC.md` on main.
- **L3 sits above L2/L1 and is transport-agnostic.** A module joins by
  descriptor and publishes by message ID whether the frame ultimately
  rides the in-process queue, a UCIe link, PCIe DMA, or Ethernet/UDP.
  Membership semantics do not change when the transport does.
- **L0 is below/behind the bridge.** Legacy transports never leak into
  module code. The bridge joins L3 as a node, declares the transport and
  capabilities it fronts, owns each wire protocol and its identification,
  and translates wire frames ⇄ common bus frames.

## What each standard is for (and is not for)

| Standard | Role in AGI | Not claimed |
|---|---|---|
| **UCIe** | Die-to-die chiplet connectivity in-package; logical model for module endpoints ("chiplet-like" addressing); can carry PCIe/CXL protocols | No UCIe PHY, flits, link training, or compliance today; current adapter is a labelled software fabric over the local bus |
| **PCIe** | General device I/O and transaction transport; conventional endpoints | No root-complex/driver implementation claimed |
| **CXL** | Coherent memory/device protocols where endpoints support them; fallback is explicit copies + software sync | No CXL controller/coherency implementation claimed |
| **Ethernet** | Universal network foundation between packages/machines/racks; UDP/IP first provider, TCP/QUIC + RoCEv2 optional per contract | No MAC/PHY; discovery/reliability/auth are separate, explicitly-scoped work |
| **CAN (inspiration only)** | Logical semantics: self-description, discovery, message-ID addressing, priority arbitration, join/leave without pre-wiring | Not a hardware CAN implementation; no automotive bus, transceivers, or bit-timing |

Rule: **a provider label is not evidence of standards compliance**
(already stated in `docs/HARDWARE_FABRIC.md`). Every provider advertises
what it actually implements; missing capabilities degrade features, never
block core startup.

## Grounding in repo history

- **PR #85** (draft, opened 2026-12-07, "Add standards-based hardware
  fabric adapter foundation", branch `feat/open-hardware-fabric-foundation`):
  introduced the optional adapter/provider registry for PCIe-over-UCIe /
  CXL-over-UCIe / Ethernet (`interconnect.c/.h`), `docs/HARDWARE_FABRIC.md`,
  and the PHY evaluation rewrite — software boundary only, no hardware
  backend, authorship unestablished. Its architecture is the L1/L2 model
  above and it survives on main in evolved form: capability-driven
  provider registry, `agi-ucie-software-fabric` as default module-message
  route over the in-process bus, UCIe lifecycle simulator as a
  deterministic contract test (explicitly not a PHY model).
- **Ethernet salvage**: draft #136 ("Define Ethernet as AGI's universal
  network foundation") and #137 (communications roadmap) were salvaged
  onto main by **PR #182** (merged 2026-12-16, `b2d35a4`):
  `docs/ETHERNET_TRANSPORT.md`, `docs/COMMUNICATIONS_IMPLEMENTATION_ROADMAP.md`,
  hardware-fabric updates, truthful status. #136 closed superseded-by-salvage.
  The portable Ethernet UDP provider (#138 lineage) is the first real L1d
  code: versioned wire envelope, explicit peer table, loopback tests,
  honest no-discovery/no-reliability/no-auth limits.
- **CAN lane (landed, PR #251 at `9baadb5`)**: `node_bus.c/.h` on main:
  runtime descriptors, dynamic register/unregister on real kernel ports,
  discovery by name/producer/receiver-count, 29-bit message IDs,
  lowest-ID arbitration with FIFO tie-break, fail-closed + recorded
  rejection of unknown/duplicate/conflicting/incompatible joins, legacy
  v0 descriptor adapter (11-bit IDs, 8-byte payloads, never truncated),
  and the one-bridge design for ISA/SCSI/serial/PS/2/PATA/SATA with safe
  explicit probing — hardware transports fail closed as unavailable until
  a real bridge driver exists; only a labelled software loopback bridge
  registers today. Stock registry is 269/269 with real handlers after #245; count remains
dynamic by design, not a constant.

So the reconciliation is not a new invention: L1/L2 came from #85 and the
Ethernet salvage; L3 is the CAN lane; L0 is the bridge both directions
already agreed on. This doc names the stack so the pieces stop sounding
like rival proposals.

## How a frame travels (examples)

1. **Module → module, same process:** L3 descriptor-checked publish by
   message ID → arbitration → L2 selects `agi-ucie-software-fabric` →
   local bounded queue → receiver mailbox. (Today's reality.)
2. **Module → chiplet accelerator (future):** same L3 publish → L2
   requirement "bulk + coherent" → CXL-over-UCIe provider if present,
   else PCIe provider with explicit copies, else recorded fail-closed.
   Module code unchanged.
3. **Module → peer machine:** same L3 publish → L2 remote-reach
   requirement → Ethernet UDP provider with versioned envelope and
   explicit peer identity; delivery class and security per
   `docs/ETHERNET_TRANSPORT.md`, never silently upgraded/downgraded.
4. **Legacy device in the wild:** bridge probes safely, identifies,
   registers as an L3 node declaring transport + capabilities, translates
   wire ⇄ bus frames. Unknown identity/format → fail closed + recorded;
   electrical/protocol semantics are never guessed.

## Invariants (stable while everything else is in flux)

- Standards over invention: new transports plug into L2 as providers of
  existing protocols; a genuinely new protocol needs Usama's explicit call.
- Flux at the edges, invariants at the core — including core files
  becoming bus modules over time; membership count (269 today) is a
  current registry size, never a design constant.
- Fail closed + recorded: unknown module, message, version, capability,
  identity, or transport rejects with a record; nothing is truncated,
  guessed, or silently rerouted. Fallback only where the contract says so
  (route-unavailable/temporarily-unusable), never hiding I/O failure.
- Legacy only in the bridge/adapter; modules speak bus frames only.
- Truthful labels: software fabric ≠ UCIe compliance; simulator ≠ PHY;
  loopback bridge ≠ hardware; enqueue ≠ processed.
- Self-contained core: no external service required for local operation;
  Ethernet scale-out is capability, not dependency.

## Sequencing / next slices

1. ~~Land CAN lane (`node_bus`)~~ — done, PR #251. Next: stock startup
   registers nodes; dynamic loading remains future work.
2. Router/fabric learn declared routes from descriptors; retire on
   unregister (follow-up already noted in the CAN lane manifest).
3. Stock modules migrate to descriptors / retire per keystone audit
   (32 keystone / 28 supporting / 66 merge / 143 remove-candidates);
   old names kept as legacy aliases through the adapter.
4. Ethernet provider hardening per its contract (discovery, reliability,
   auth as separate scoped slices; PQC ingress lineage already on main).
5. Real L1 backends only with real hardware targets: PCIe device path,
   then CXL coherency where endpoints exist, UCIe when a package target
   exists. Each lands as an L2 provider advertising measured capability —
   no label-first claims.
6. Bridge drivers per legacy transport, one backend at a time inside the
   one bridge module, each with safe-probe + identity tests before any
   frame translation is trusted.

## Open questions for Usama

- First real hardware target (board/package) to anchor L1 backend order?
- Ethernet discovery/auth scope: stay explicit-peer, or adopt a standard
  discovery protocol as its own slice?
- Does any module class get to require coherency (CXL) as a hard
  requirement, or is explicit-copy fallback always acceptable?
