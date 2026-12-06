# PHY evaluation — communication transports for module traffic

Evaluation only. Nothing in this document is implemented beyond
the current transport. The question it answers: as agi's modules
start talking to each other (see `PROTOCOLS.md`), should the
physical transport stay in-process, or should another PHY be
adopted — and what would make us revisit that answer?

## 1. What exists today

One transport: in-process port queues (`port.c`). Each module
owns a bounded FIFO queue (`MAX_MESSAGES` deep); `port_send`
copies the payload in under a mutex, stamps a monotonic `ts_ns`,
and wakes the reactor via condition variable. The reactor drains
every port each cycle and dispatches to `handle_message`.

Properties of the current PHY, stated plainly:

- **Ordering:** strict FIFO per port. No ordering across ports.
- **Reliability:** best-effort. A full queue refuses the send and
  increments a per-port drop counter (`port_dropped`). In-flight
  messages do not survive a restart.
- **Envelope:** `Message` is pointer-free (ints, fixed-size byte
  buffer, timestamps, one `uintptr_t` correlation word). It can
  be serialized as-is; nothing in the fabric depends on shared
  pointers.
- **Measured cost** (this development VM, 64-byte payloads,
  throwaway bench against `port.c`): ~119 ns per send+receive
  pair, ~7.2M messages/s enqueue+drain. These are indicative
  single-machine numbers, not a performance claim; the point is
  the order of magnitude — the transport is not the bottleneck
  for anything the current system does.

## 2. Candidates

### A. In-process queues (current)

As above. Zero deployment cost, already tested (test_kernel,
test_reactor, test_message_path), works identically on the
Windows build (the only platform code is the monotonic clock,
which already has a QPC path). Failure domain = the process: one
module crashing takes the fabric with it. Cannot cross a process
boundary, so "cells" cannot yet be separate processes.

### B. Shared memory (POSIX shm / mmap ring buffers)

Same latency class as A (no syscall on the hot path), crosses
process boundaries on one machine. Costs: hand-rolled ring
buffer correctness (memory ordering, torn reads, crashed-writer
recovery), platform split (POSIX shm vs Windows file mappings),
and a new failure mode where a dead writer leaves the ring in an
unknown state. Buys nothing until modules actually run as
separate processes.

### C. Unix domain sockets

Cross-process on one machine, kernel-mediated: ordering and
flow control come free, a crashed peer is detectable (EOF),
backpressure is real. Cost: a syscall per send/receive (typical
round trips are microseconds, i.e. 10–50× the current in-process
cost — still far below anything the current workload needs),
framing code, and a Windows story (AF_UNIX exists on modern
Windows but the build would need a second code path or a
named-pipe fallback). No network reach.

### D. TCP sockets

The only candidate that crosses machines. Everything in C plus:
serialization discipline becomes mandatory, partial writes,
reconnection, and a security surface (who may connect to a cell?)
that does not exist today. Latency on loopback is similar to C;
across a network it is whatever the network is. This is the PHY
a future node-to-node design would use — but note the ecosystem
direction (AIDB) already puts node interop on HTTPS + A2A at a
higher layer; raw TCP between agi modules would be a second,
lower-level answer to the same question and should not be
adopted without reconciling the two.

### E. Pipes (anonymous / named)

Anonymous pipes only connect parent/child processes; named pipes
(FIFOs) are Unix-only and awkward for many-to-many traffic
(one writer/reader pairing per pipe, blocking open semantics).
Strictly dominated by C for this use case. Windows named pipes
are a different API again.

### F. File-based channels

Write messages to files, poll or watch for changes. Durable
across restarts — the one property no other candidate has — at
millisecond-plus latency, polling cost, and partial-write
hazards. Wrong shape for neuron-firing traffic; right shape for
a future audit/outbox log, which is a different feature.

## 3. Comparison

| Criterion | A in-process | B shm | C Unix sock | D TCP | E pipes | F files |
| --- | --- | --- | --- | --- | --- | --- |
| Latency | ~0.1 µs (measured) | ~0.1 µs class | µs class | µs–ms | µs class | ms+ |
| Throughput | ~7M msg/s (measured) | high | high | network-bound | medium | low |
| Ordering | FIFO/port | DIY | stream FIFO | stream FIFO | FIFO | DIY |
| Reliability | counted drops | DIY | kernel flow control | + reconnect DIY | kernel | durable, DIY atomicity |
| Cross-process | no | same machine | same machine | yes | limited | yes |
| Cross-machine | no | no | no | yes | no | shared FS only |
| Portability (Win build) | yes | split API | partial | yes (Winsock split) | split | yes |
| Complexity | shipped | high | medium | high | medium | medium |
| Crash isolation | none | partial | yes | yes | yes | yes |

## 4. Fit with the direction of the project

The cellular vision wants modules as autonomous cells that could
eventually live in separate processes or nodes, and the long-term
trajectory includes the system generating its own assembly per
architecture (`code_generation.c`). Both argue for keeping the
*envelope* transport-neutral — which it already is — rather than
for adopting a second transport now:

- A generated-assembly future needs a stable, simple ABI at the
  cell boundary. The current `port_send`/`Message` pair is that
  ABI. Any future PHY should sit *behind* it, not replace it.
- Cells-as-processes is a supervision/isolation decision first
  (the reactor already restarts failing handlers in-process) and
  a transport decision second. Adopting C or D before any module
  needs process isolation pays the complexity for a hypothetical.

## 5. Recommendation

**Keep in-process port queues as the only shipping PHY.** Do not
implement a second transport now. Preserve the two properties
that keep the door open cheaply:

1. `Message` stays pointer-free and fixed-size (serialize-ready).
2. All sends keep flowing through `port_send`/`kernel_send` —
   the single choke point where a future PHY would slot in
   behind the existing API.

## 6. Revisit triggers

Reopen this evaluation when any of these becomes true:

- A module genuinely needs process isolation (untrusted code,
  crash containment beyond reactor restart, or a module written
  in another language/runtime).
- Node-to-node agi traffic is designed — reconcile with the
  ecosystem's HTTPS + A2A interop plane before choosing raw TCP.
- The drop counters or `ts_ns` measurements show the current PHY
  saturating in practice (sustained `port_dropped > 0`, or
  send→deliver latency becoming a budget item). Today neither is
  observed.
- In-flight durability becomes a requirement (then F, as an
  outbox, joins A rather than replacing it).
- Windows runtime tests come online and a candidate's Windows
  story needs re-checking against a real test run (today Windows
  CI builds but runs no tests).
