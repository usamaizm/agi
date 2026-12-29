# Perception sensors: conditioning, statistics, health

Status: implemented in `sensors.c`/`sensors.h` (lane AF), production
path — both `sensors_run()` and `sensor_read()` sample through the
same pipeline. No new module is registered; the stock module count
is unchanged.

## Why

Before this slice a raw `SensorReadFn` value propagated unchecked:
a non-finite or wildly out-of-range reading reached subscribers, the
sense aggregate, homeostatic accumulators, and typed `Observation`
messages (where cognition then rejected non-finite values at its own
boundary, silently). There was no calibration, no spike handling,
and no way to ask whether a sensor was fresh, stale, or faulting —
only a value and a timestamp.

## Pipeline

Every sample passes one pipeline before delivery:

```
raw -> finite check -> calibration (raw*scale + offset)
    -> optional range check -> optional median-of-3 filter
    -> delivered value
```

- **Rejection is fail-closed and honest.** A non-finite raw or
  calibrated value, or a calibrated value outside the configured
  range, is counted and never delivered. Nothing is clamped into a
  plausible-looking substitute. The last accepted value and its
  timestamp are preserved, so staleness stays visible.
  `sensor_read()` on a rejected sample returns `AGI_ERR_STATE` and
  reports the last accepted value/timestamp/precision.
- **Defaults preserve prior behavior** (identity calibration, no
  range, no filter) except that non-finite readings no longer
  propagate.
- **Median-of-3** (opt-in per sensor) suppresses a single-sample
  spike; until the window fills, the calibrated value is delivered.
  Configuring a sensor resets its median window — samples gathered
  under an old calibration are not comparable.
- **Built-ins are range-guarded**: `port_queue_depth`,
  `process_rss_kb`, and `port_drops_total` reject negative readings
  (a negative count is a fault, not a measurement) with generous
  sanity caps; `stdin_line` is bounded by its line buffer.
- **Re-registering a name** installs a new source and resets
  conditioning and statistics: prior calibration described the old
  source.
- `sensor_set_precision()` now rejects non-finite precision with
  `AGI_ERR_INVALID` instead of storing NaN.

## API

- `sensor_configure(id, &SensorConditioning)` /
  `sensor_conditioning(id, &out)` — invalid configuration (zero or
  non-finite scale, non-finite offset/bounds, `range_min >
  range_max`) returns `AGI_ERR_INVALID` with the previous
  configuration untouched; unknown id returns `AGI_ERR_NOT_FOUND`.
- `sensor_stats(id, &SensorStats)` — accepted count, rejects split
  by cause (non-finite vs range), consecutive rejects, min/max/mean
  of delivered values, last accepted time. Min/max/mean are 0 until
  the first accepted sample; they describe delivered values, not
  raw ones.
- `sensor_health(id, now_ms, stale_after_ms, &out)` —
  `UNKNOWN` (no source, or never sampled), `FRESH`, `STALE` (last
  accepted older than `stale_after_ms`), or `FAULT` (three or more
  consecutive rejects, or rejecting with nothing ever accepted).
  A non-positive `stale_after_ms` or a `now_ms` before the last
  accepted sample is `AGI_ERR_INVALID` with the output untouched.

## Honest limits

- Conditioning is per-sensor and caller-configured; nothing yet
  auto-calibrates, learns a range, or detects drift/stuck-at values
  beyond reject counting.
- Health is a query, not an event: no fault/stale notification is
  published, and `agi status` does not print sensor health yet.
- The sensor table is still capped at 8 slots with 3 legacy
  no-source seeds (`camera_front`, `lidar_top`, `gyro`); no device
  exists for them and none is claimed.
- Statistics are process-lifetime and reset on `sensors_init()` /
  re-registration; nothing is persisted.
- Knowledge promotion is untouched: a conditioned reading is still
  just a reading, never an ACCEPTED fact.

See [Protocols](PROTOCOLS.md) §10 for the typed observation contract
these readings feed.
