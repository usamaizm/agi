#ifndef SENSORS_H
#define SENSORS_H

/*
 * sensors.h — named measurement sources.
 *
 * Flesh-out per evolution research §16.8: a sensor is a named source
 * with a read function. Readings carry a monotonic timestamp and a
 * precision (how much to trust the value). Subscriptions push
 * MSG_NOTIFY when a value moves past a threshold — event-driven: no
 * change, no message.
 *
 * The previous implementation fabricated values with rand(); that is
 * gone. A sensor with no attached source keeps its last value and
 * its last_updated stays 0 ("never read") — honest staleness instead
 * of invented data. The three legacy seed entries (camera_front,
 * lidar_top, gyro) have no source attached: no device exists.
 *
 * Sensor.last_updated is now clock_now_ms() (monotonic ms), not
 * time(NULL) seconds. The field type is fixed-width int64_t.
 *
 * Built-in real sensors registered at init: "port_queue_depth"
 * (total queued messages, or one watched port) and "process_rss_kb"
 * (getrusage ru_maxrss; OS units — KB on Linux, bytes on macOS;
 * precision 0 on Windows where it is unimplemented).
 * sensors_register_stdin() adds the "stdin_line" sensor — the
 * REPL-as-sensor keystone: input lines become sensor events that
 * reactor can dispatch, instead of a blocking fgets loop.
 */

#include "sensor.h"
#include <stdint.h>
#include "module.h"
#include "port.h"
#include "error.h"

typedef struct {
    Sensor sensors[8];
    int count;
} SensorsState;

typedef float (*SensorReadFn)(void* ctx);

void sensors_init(void* state);
void sensors_run(void* state);

/* Timer activation contract: MSG_TIMER with this exact 32-bit payload.
 * Handler tranche 3: accepting the timer message SAMPLES every
 * registered source through the conditioning pipeline and publishes
 * accepted readings (subscriber MSG_NOTIFY past threshold, typed
 * Observation while cognition delivery is ready, accumulator and
 * sense updates). Rejected readings reach nobody and are counted in
 * the per-sensor statistics, so stale/fault health is observable
 * from handler-driven samples alone. The kernel also invokes
 * sensors_run() after an accepted activation; that follow-up run is
 * coalesced (consumed once, no second sample) so one activation
 * never double-counts. A direct sensors_run() with no preceding
 * handler sample samples normally.
 *
 * Typed commands arrive as MSG_REQUEST with this exact payload.
 * SAMPLE_ALL is the timer behaviour on demand. SAMPLE_ONE samples
 * and publishes one sensor by id; unknown id, no source, or a
 * conditioning reject returns -1 with the last accepted reading
 * preserved (the reject is still counted). Any malformed message
 * (wrong type/size/magic/op) returns -1 and samples nothing. */
#define SENSORS_TIMER_MAGIC UINT32_C(0x53454E53)
#define SENSORS_COMMAND_MAGIC UINT32_C(0x53454E43) /* "SENC" */
typedef enum {
    SENSORS_OP_SAMPLE_ALL = 1,
    SENSORS_OP_SAMPLE_ONE = 2
} SensorsOp;
typedef struct {
    uint32_t magic;     /* SENSORS_COMMAND_MAGIC */
    uint32_t op;        /* SensorsOp */
    int32_t sensor_id;  /* SAMPLE_ONE only; ignored otherwise */
} SensorsCommand;

/* Outcome of the most recent handler- or run-driven sampling pass.
 * sampled = sources read; accepted + rejected == sampled;
 * notified/observations = successful publishes of accepted values. */
typedef struct {
    uint32_t sampled;
    uint32_t accepted;
    uint32_t rejected;
    uint32_t notified;
    uint32_t observations;
} SensorsSampleSummary;
void sensors_last_sample_summary(SensorsSampleSummary* summary_out);
int sensors_handle_message(const Message* msg);
void sensors_cleanup(void* state);

agi_status sensor_register(const char* name, int type, SensorReadFn read_fn, void* ctx);
int sensor_id_by_name(const char* name);   /* sensor id, or -1 if unknown */
agi_status sensor_read(int id, float* value_out, int64_t* timestamp_ms_out, float* precision_out);
agi_status sensor_subscribe(int id, int port, float change_threshold);
agi_status sensor_set_precision(int id, float precision);

/* --- Perception conditioning (lane AF) -------------------------------
 * Every raw reading, from sensors_run() and sensor_read() alike,
 * passes one conditioning pipeline before it can reach a subscriber,
 * the sense aggregate, an accumulator, or a typed Observation:
 *
 *   raw -> finite check -> calibration (raw*scale + offset)
 *       -> optional range check -> optional median-of-3 filter
 *       -> delivered value
 *
 * A non-finite raw value, a non-finite calibrated value, or a
 * calibrated value outside the configured range is REJECTED:
 * counted, never delivered, and the last accepted value/timestamp
 * are preserved (honest staleness, never a fabricated or clamped
 * substitute). sensor_read() on a rejected sample returns
 * AGI_ERR_STATE and reports the last accepted value/timestamp.
 * Defaults are identity calibration, no range, no filter, so an
 * unconfigured sensor behaves exactly as before except that
 * non-finite readings no longer propagate. Re-registering a name
 * installs a new source and resets conditioning and statistics.
 */
typedef struct {
    int has_range;        /* nonzero: reject outside [range_min, range_max] */
    float range_min;
    float range_max;
    float scale;          /* finite, nonzero; default 1 */
    float offset;         /* finite; default 0 */
    int median_filter;    /* nonzero: median of last 3 accepted samples */
} SensorConditioning;

agi_status sensor_configure(int id, const SensorConditioning* cfg);
agi_status sensor_conditioning(int id, SensorConditioning* cfg_out);

typedef struct {
    uint64_t accepted;
    uint64_t rejected_nonfinite;
    uint64_t rejected_range;
    uint64_t consecutive_rejects;
    float min_value;      /* delivered values; 0 when accepted == 0 */
    float max_value;
    float mean_value;
    int64_t last_accepted_ms; /* 0 = never accepted */
} SensorStats;

agi_status sensor_stats(int id, SensorStats* stats_out);

typedef enum {
    SENSOR_HEALTH_UNKNOWN = 0, /* no source, or never sampled */
    SENSOR_HEALTH_FRESH,       /* accepted within stale_after_ms */
    SENSOR_HEALTH_STALE,       /* last accepted older than stale_after_ms */
    SENSOR_HEALTH_FAULT        /* rejecting: >=3 consecutive, or never accepted */
} SensorHealth;

/* stale_after_ms must be > 0 and now_ms must not precede the last
 * accepted sample; otherwise AGI_ERR_INVALID and *health_out is
 * untouched. */
agi_status sensor_health(int id, int64_t now_ms, int64_t stale_after_ms,
                         SensorHealth* health_out);
void sensors_watch_port(int port);              /* port for the queue-depth sensor; -1 = total */
agi_status sensors_register_stdin(void);
const char* sensors_last_stdin_line(void);

/* Milestone B: the harness pushes typed-delivery readiness here once
 * the cognition handler is installed and verified (and clears it when
 * the handler is lost). sensors_run gates its typed observation sends
 * on this mirror so it never calls into the harness or kernel. */
void sensors_set_cognition_observations_ready(int ready);

SensorsState* sensors_module_state(void);
Module* sensors_module(void);

#endif
