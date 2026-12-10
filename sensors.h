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

/* Timer activation contract: MSG_TIMER with this exact 32-bit payload. */
#define SENSORS_TIMER_MAGIC UINT32_C(0x53454E53)
int sensors_handle_message(const Message* msg);
void sensors_cleanup(void* state);

agi_status sensor_register(const char* name, int type, SensorReadFn read_fn, void* ctx);
int sensor_id_by_name(const char* name);   /* sensor id, or -1 if unknown */
agi_status sensor_read(int id, float* value_out, int64_t* timestamp_ms_out, float* precision_out);
agi_status sensor_subscribe(int id, int port, float change_threshold);
agi_status sensor_set_precision(int id, float precision);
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
