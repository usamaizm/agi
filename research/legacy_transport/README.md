# Archived event and message prototypes

These files are preserved as research history and are **not** part of the
application build or module registry.

The prototypes had no callers outside their own files or registry wiring:

- `event.c` incremented counters but did not retain the supplied event type,
  source, or payload; `event_get_type()` always returned zero.
- `event_log.c` depended on the legacy `Event` record and had no consumers.
- `events.c` maintained a named-kind counter with no runtime callers.
- `message.c` created a local `AppMessage` and discarded it after updating
  counters.
- `messages.c` implemented a second queue with no runtime callers.

The maintained runtime has one message transport:
[`port.c`](../../port.c) / [`port.h`](../../port.h), and one typed event
publication/logging facade:
[`event_bus.c`](../../event_bus.c) / [`event_bus.h`](../../event_bus.h).

Do not register or build these archived prototypes again without a concrete
consumer, an explicit ownership decision, and focused tests. Extend the port
fabric or event bus when those contracts fit, rather than creating another
queue or event store.
