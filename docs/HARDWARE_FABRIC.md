# AGI hardware backbone and compatibility architecture

Status: **software capability contracts and the logical UCIe software-fabric adapter are implemented; physical standards backends are not implemented**.

## Architectural intent

The AGI core is processor- and vendor-independent. Modules express logical communication, memory, and execution requirements through stable AGI contracts. They do not select x86 versus ARM, address device registers, or assume a particular board, chipset, OS, accelerator, or interconnect generation.

The long-lived connectivity backbone targets four complementary standards:

- **UCIe** — die-to-die connectivity within compatible packages.
- **CXL** — coherent memory/device protocols, supported over appropriate physical links and endpoint implementations.
- **PCIe** — general device I/O and transaction transport.
- **Ethernet** — communication between packages, computers, racks, and clusters.

These are not four serial layers. UCIe can carry supported PCIe or CXL protocols; PCIe provides conventional device connectivity; Ethernet is the scale-out network path. Runtime providers advertise what they actually implement.

## Ethernet as the universal system-level network foundation

AGI's chosen direction is Ethernet plus IP for system-level communication between processes, hosts, boards, and AGI systems. The detailed wire-format, endpoint-addressing, delivery-class, RDMA boundary, security, and implementation contract is maintained in [Ethernet transport contract](ETHERNET_TRANSPORT.md). The UDP provider is currently an isolated fail-closed prototype and the PQC QUIC transport is not yet a registered runtime provider; see [Ethernet transport contract](ETHERNET_TRANSPORT.md).

Ethernet is the network foundation, not a replacement for UCIe die-to-die links, PCIe device I/O, or CXL coherent-memory/device protocols. All providers must expose the same logical AGI endpoint contract. MAC addresses are link-local interface identifiers; AGI endpoint IDs are stable logical identities, while IP addresses and transport ports locate reachable services.

The sequenced implementation plan, acceptance criteria, and outstanding communications work are tracked in [Communications implementation roadmap](COMMUNICATIONS_IMPLEMENTATION_ROADMAP.md).

## Capability-driven provider model

`interconnect.h/.c` retains the original path registry for source compatibility and adds a generic provider registry:

- Providers register a name, transport class, priority, callback, and runtime capability record.
- Capabilities include message/bulk transfer, coherent memory, DMA, remote reach, ordering, software/legacy classification, protocol revision, maximum payload, hardware generation, and reported link rate.
- Callers state minimum requirements. Selection chooses the highest-priority provider satisfying those requirements.
- `interconnect_send_auto` tries lower-priority eligible providers only when a provider reports `AGI_ERR_NOT_FOUND` (route unavailable) or `AGI_ERR_STATE` (temporarily unusable). Invalid requests and I/O failures are not silently hidden by fallback.
- Legacy and software providers can be explicitly allowed or excluded by each request. Selection is capability-based, not based on CPU architecture or vendor name.

Discovery is exact: `interconnect_provider_count`, `interconnect_provider_info`, and `interconnect_find_provider` report registered providers with priority, transport, capabilities, and attempt/success/fallback counters. Equal-priority providers are all eligible for fallback in registration order; a provider is never retried within one send. Provider registration is a startup-time operation before reactor/worker threads. The registry itself is not a concurrent hot-plug manager. A future topology service must serialize discovery, registration, removal, and in-flight teardown.

## UCIe as the software fabric

AGI's current UCIe implementation is a **logical software fabric adapter** and the default route for ordinary module-to-module unicast messages. During `init_phase_modules()`, startup registers `agi-ucie-software-fabric` and the lower-priority `agi-in-process-bus` provider before module work or runtime threads begin. The public `bus_send` / `bus_send_typed` APIs only select and dispatch through the already-initialized provider registry; registration is not performed on the message-send hot path. The UCIe adapter's private local-queue bridge forwards into the existing bounded in-process bus implementation, preserving source, target, payload, message type, and correlation identifier. Modules therefore use one stable bus API while transport policy selects the UCIe fabric. Explicit remote-node routing is not implied by this local adapter.

This means application modules can address logical chiplet-like endpoints through the default UCIe-labelled fabric path without requiring a UCIe controller. The provider remains software-only; the underlying queue is the current local implementation. It does **not** mean the software is emitting UCIe flits or implementing the UCIe protocol stack. The current bridge inherits the local bus's payload limit, queue capacity, and delivery semantics. A successful enqueue is not proof that the receiving module processed the message.

## Backward and legacy compatibility

Legacy compatibility is a first-class route policy, not an emulation claim:

| Requirement | Preferred route | Compatibility/fallback |
|---|---|---|
| In-package chiplet link | UCIe | Host-mediated transfer through an available host interface |
| Coherent shared memory | CXL | Conventional RAM with explicit copies and software synchronization |
| Device I/O | Current PCIe | Older PCIe generations, subject to endpoint/root-complex negotiation |
| Network transfer | Current Ethernet | Older Ethernet rates and TCP/IP over supported NICs |
| Same-process module messages | UCIe logical fabric | In-process bus/port queue implementation underneath the adapter |
| Accelerator execution | Supported modern accelerator | Older supported accelerator, then CPU implementation |
| Large data persistence | Memory/device path | Existing filesystem/storage interfaces; not a low-latency interconnect |

USB, SATA, and legacy buses may be integrated as peripheral/storage providers when useful. They are not equivalent performance replacements for PCIe, CXL, UCIe, or Ethernet.

A machine does not need every standard. Missing capabilities reduce performance or disable only the dependent feature, not prevent AGI core startup. If coherent memory is unavailable, use explicit buffer ownership and copies. If remote networking is unavailable, retain local operation. If accelerators are absent, use supported CPU execution paths.

## Processor and platform independence

The core API contains no CPU architecture enum because AGI modules must not branch on instruction-set identity. Platform-specific code belongs in optional providers and build/driver integration layers. Providers may internally use x86, ARM, RISC-V, vendor SDKs, firmware, or OS driver APIs, but those details do not leak into module contracts.

Portability does not promise that all hardware features exist on every machine. It means the same AGI architecture can operate with the capabilities available on each supported platform.

## UCIe lifecycle simulator

The test-only `tests/ucie_simulator.c` models provider lifecycle without claiming physical UCIe behavior. Its states are RESET, INITIALIZED, TRAINING, ACTIVE, and FAILED. Registration is rejected until the simulated link is ACTIVE; sends fail while FAILED; recovery returns to INITIALIZED and requires training again. The simulator test verifies provider selection, payload accounting, correlation IDs, failed-link behavior, and lifecycle transitions.

The simulator is a deterministic contract test, not a PHY model: it does not implement electrical training, sideband management, adapter/retimer behavior, protocol-layer negotiation, flit encoding, CRC/replay, lane repair, power management, or interoperability. It must never be registered as a production hardware provider.

## Standards and compliance boundary

A provider label is not evidence of standards compliance. The current UCIe software adapter is a software-only message transport. Physical UCIe compliance, interoperability, latency, bandwidth, coherency, and power claims require a real implementation and appropriate validation. CXL, PCIe, and Ethernet physical/device backends likewise remain separate implementation work.


## Local bus and shared memory

`local_bus.c` / `local_bus.h` provide the explicit in-process endpoint API used by the UCIe software adapter. The adapter preserves message type and correlation ID while delivering through AGI's existing bounded port queues. `shared_memory.c` / `shared_memory.h` provide named, bounded memory regions shared by modules in the same process, with generation-checked handles, reference counting, unlink semantics, and bounds-checked copy operations. Direct mapped-pointer access is available for throughput; callers must synchronize concurrent direct access themselves. This implementation is process-local and is not an OS shared-memory mapping or a cross-process transport.


The OS-backed mapping API is deliberately a storage primitive, not a synchronization protocol. The creator must finish `shared_memory_os_create()` before notifying peers that the name is ready; opening a name while it is still being initialized is outside the contract. Processes sharing a mapping must provide their own process-shared synchronization and ownership protocol before concurrent reads/writes. The returned data pointer is valid only in the process that owns that handle and must not be serialized or reused in another process. On POSIX, the name remains available until explicitly unlinked even after handles close; on Windows, the named mapping is released when its final handle closes. POSIX objects are created with owner-only permissions. These differences are intentional and callers must not assume identical unlink/lifetime semantics across platforms.
