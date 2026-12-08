# AGI hardware backbone and compatibility architecture

Status: **capability-driven software contracts and tests are implemented in this branch; physical standards backends are not implemented**.

## Architectural intent

The AGI core is processor- and vendor-independent. Modules express logical communication, memory, and execution requirements through stable AGI contracts. They do not select x86 versus ARM, address device registers, or assume a particular board, chipset, OS, accelerator, or interconnect generation.

The long-lived connectivity backbone targets four complementary standards:

- **UCIe** — die-to-die connectivity within compatible packages.
- **CXL** — coherent memory/device protocols, supported over appropriate physical links and endpoint implementations.
- **PCIe** — general device I/O and transaction transport.
- **Ethernet** — communication between packages, computers, racks, and clusters.

These are not four serial layers. UCIe can carry supported PCIe or CXL protocols; PCIe provides conventional device connectivity; Ethernet is the scale-out network path. Runtime providers advertise what they actually implement.

## Capability-driven provider model

`interconnect.h/.c` retains the original path registry for source compatibility and adds a generic provider registry:

- Providers register a name, transport class, priority, callback, and runtime capability record.
- Capabilities include message/bulk transfer, coherent memory, DMA, remote reach, ordering, software/legacy classification, protocol revision, maximum payload, hardware generation, and reported link rate.
- Callers state minimum requirements. Selection chooses the highest-priority provider satisfying those requirements.
- `interconnect_send_auto` tries lower-priority eligible providers only when a provider reports `AGI_ERR_NOT_FOUND` (route unavailable) or `AGI_ERR_STATE` (temporarily unusable). Invalid requests and I/O failures are not silently hidden by fallback.
- Legacy and software providers can be explicitly allowed or excluded by each request. Selection is capability-based, not based on CPU architecture or vendor name.

Provider registration is a startup-time operation before reactor/worker threads. The registry itself is not a concurrent hot-plug manager. A future topology service must serialize discovery, registration, removal, and in-flight teardown.

## Backward and legacy compatibility

Legacy compatibility is a first-class route policy, not an emulation claim:

| Requirement | Preferred route | Compatibility/fallback |
|---|---|---|
| In-package chiplet link | UCIe | Host-mediated transfer through an available host interface |
| Coherent shared memory | CXL | Conventional RAM with explicit copies and software synchronization |
| Device I/O | Current PCIe | Older PCIe generations, subject to endpoint/root-complex negotiation |
| Network transfer | Current Ethernet | Older Ethernet rates and TCP/IP over supported NICs |
| Same-host communication | Shared memory / coherent path | Existing process-local bus and port queues |
| Accelerator execution | Supported modern accelerator | Older supported accelerator, then CPU implementation |
| Large data persistence | Memory/device path | Existing filesystem/storage interfaces; not a low-latency interconnect |

USB, SATA, and legacy buses may be integrated as peripheral/storage providers when useful. They are not equivalent performance replacements for PCIe, CXL, UCIe, or Ethernet.

A machine does not need every standard. Missing capabilities reduce performance or disable only the dependent feature, not prevent AGI core startup. If coherent memory is unavailable, use explicit buffer ownership and copies. If remote networking is unavailable, retain local operation. If accelerators are absent, use supported CPU execution paths.

## Processor and platform independence

The core API contains no CPU architecture enum because AGI modules must not branch on instruction-set identity. Platform-specific code belongs in optional providers and build/driver integration layers. Providers may internally use x86, ARM, RISC-V, vendor SDKs, firmware, or OS driver APIs, but those details do not leak into module contracts.

Portability does not promise that all hardware features exist on every machine. It means the same AGI architecture can operate with the capabilities available on each supported platform.

## Existing software path and integration boundary

The existing `bus.c` / `fabric.c` / `port.c` path remains intact and remains the current production local-message implementation. Startup explicitly registers `agi-in-process-bus` as a low-priority software provider through `interconnect_bus.c`; it is available to `interconnect_send_auto` when the caller permits software fallback. Existing module messaging is not silently rerouted and remains unchanged. This bridge adapts to `bus_send_typed` without changing modules.

## Standards and compliance boundary

A provider label is not evidence of standards compliance. Real providers must be implemented against actual controller/PHY hardware, firmware, OS drivers, and the relevant specification revision. This branch does not implement UCIe PHY training, PCIe enumeration/DMA/IOMMU, CXL coherency or memory pooling, Ethernet MAC/PHY, RDMA/RoCE, or hardware compliance tests. No fake hardware provider is shipped.

## Invariants

1. AGI modules depend on stable logical contracts, never vendor registers or CPU-specific code.
2. Capability discovery and protocol-version negotiation precede route use.
3. Legacy and software fallbacks remain available when the request permits them.
4. Missing optional hardware never prevents core startup.
5. Fallback must preserve required semantics; never substitute non-coherent memory for coherent memory when coherence is required.
6. No provider claims standards support until real implementation and validation.
7. Existing modules, bus, event system, fabric, and source layout remain intact.
8. New providers must test ordering, ownership, backpressure, completion, disconnect/reset, recovery, security, and teardown.

## Implementation roadmap

1. Implement a software/local provider bridge to the existing bus/port path.
2. Add portable shared-memory and socket providers for cross-process and same-host use, with explicit serialization and crash recovery.
3. Add Ethernet/IP providers and authenticated node identity; evaluate RDMA only as an optional capability.
4. Integrate PCIe and CXL through selected OS/controller driver APIs.
5. Integrate UCIe through actual compatible PHY/controller and package designs.
6. Add topology discovery, hot-plug lifecycle, conformance, fault-injection, and cross-architecture CI for x86, ARM, and RISC-V.

## OS-backed shared memory

`shared_memory_os.c` / `shared_memory_os.h` add a separate OS-backed mapping API for cross-process data exchange. POSIX platforms use named shared-memory objects and shared mappings; Windows uses named file-mapping objects. The API exposes a process-local mapping handle, a bounded data pointer, explicit close, and name unlink where the OS supports POSIX unlink semantics. Names are restricted to portable ASCII characters. The original `shared_memory` API remains the lightweight same-process registry.

The cross-process test creates a region in one process and verifies that a separately opened mapping in a child process can write data observed by the parent. On Windows, the test uses a second mapping handle in the same process because the Windows build currently runs the shared-memory test without a separate-process harness. Windows removes named mappings when the final handle closes and does not provide POSIX-style immediate unlink; `shared_memory_os_unlink` therefore reports `AGI_ERR_STATE` on Windows rather than pretending to unlink.

The caller must coordinate creation completion before another process opens a region and must provide its own synchronization for concurrent data access.
