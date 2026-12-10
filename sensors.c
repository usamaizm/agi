#include "sensors.h"
#include "sense.h"
#include "accumulators.h"
#include "clock.h"
#include "memory_safety.h"
#include "observation.h"
#include "port.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef _WIN32
#include <poll.h>
#include <sys/resource.h>
#include <unistd.h>
#endif

#define SENSOR_MAX_SUBSCRIPTIONS 4
#define SENSOR_STDIN_LINE_MAX 512

typedef struct {
    SensorReadFn read_fn;
    void* ctx;
    float precision;
    int has_source;
    int sub_port[SENSOR_MAX_SUBSCRIPTIONS];
    float sub_threshold[SENSOR_MAX_SUBSCRIPTIONS];
    float sub_last_value[SENSOR_MAX_SUBSCRIPTIONS];
    int sub_count;
} SensorSource;

static SensorsState sensors_state = {0};
static SensorSource sources[8] = {0};
static int watched_port = -1;
static char stdin_line[SENSOR_STDIN_LINE_MAX] = {0};

/* Milestone B: per-source observation sequence, one counter per sensor
 * slot. Incremented on every typed-send attempt, so a failed send
 * still advances the sequence and the gap is visible at the receiver
 * (design §3.2). Deliberately NOT reset by sensors_init: the
 * cognition dedup table also survives restarts, so restarting the
 * sequence would turn a live stream into replays. */
static uint32_t observation_seq[8] = {0};

/* Milestone B: typed-delivery readiness mirror. The harness owns the
 * authoritative flag (harness_cognition_observations_ready) and pushes
 * it here; sensors_run never calls into the harness or kernel, so
 * this file keeps linking standalone (test_sensors links neither).
 * Defaults to off: no typed send is ever attempted without the
 * harness having installed and verified the cognition handler. */
static int cognition_observations_ready = 0;

void sensors_set_cognition_observations_ready(int ready) {
    cognition_observations_ready = ready ? 1 : 0;
}

static Sensor* find_sensor(int id, int* index_out) {
    for (int i = 0; i < sensors_state.count; i++) {
        if (sensors_state.sensors[i].id == id) {
            if (index_out) *index_out = i;
            return &sensors_state.sensors[i];
        }
    }
    return NULL;
}

static float queue_depth_read(void* ctx) {
    (void)ctx;
    PortManager* pm = get_port_manager();
    if (watched_port >= 0) return (float)port_available(pm, watched_port);
    int total = 0;
    for (int i = 0; i < pm->port_count; i++) total += port_available(pm, i);
    return (float)total;
}

/* Homeostatic twin: a regulated variable tracking a sensor's
 * reading level (setpoint 0, ~1.4s half-life leak). Idempotent. */
static void ensure_sensor_accumulator(const char* name) {
    if (!accumulator_find(name)) {
        accumulator_create(name, 0.0f, 0.0005f, -1e9f, 1e9f);
    }
}

static float drops_read(void* ctx) {
    (void)ctx;
    PortManager* pm = get_port_manager();
    long total = 0;
    for (int i = 0; i < pm->port_count; i++) {
        long d = port_dropped(pm, i);
        if (d > 0) total += d;
    }
    return (float)total;
}

static float rss_read(void* ctx) {
    (void)ctx;
#ifndef _WIN32
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0) return 0.0f;
    return (float)ru.ru_maxrss;   /* KB on Linux, bytes on macOS */
#else
    return 0.0f;   /* unimplemented on Windows; precision 0 says so */
#endif
}

static float stdin_read(void* ctx) {
    (void)ctx;
#ifndef _WIN32
    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    pfd.revents = 0;
    if (poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
        if (fgets(stdin_line, sizeof(stdin_line), stdin)) {
            return (float)strlen(stdin_line);
        }
    }
#endif
    return (float)strlen(stdin_line);   /* last line (or 0); never blocks */
}

void sensors_init(void* state) {
    SensorsState* s = (SensorsState*)state;
    if (!s) return;
    memset(s, 0, sizeof(SensorsState));
    memset(sources, 0, sizeof(sources));
    stdin_line[0] = '\0';

    /* Legacy seed entries: no device attached, no source. Their
     * value stays 0 and last_updated stays 0 ("never read"). */
    s->sensors[0] = (Sensor){1, "camera_front", 0, 0.0f, 0};
    s->sensors[1] = (Sensor){2, "lidar_top", 1, 0.0f, 0};
    s->sensors[2] = (Sensor){3, "gyro", 2, 0.0f, 0};
    s->count = 3;

    sensor_register("port_queue_depth", 100, queue_depth_read, NULL);
    sensor_register("process_rss_kb", 101, rss_read, NULL);
    sensor_register("port_drops_total", 103, drops_read, NULL);
#ifdef _WIN32
    int rss_index = -1;
    Sensor* rss = find_sensor(5, &rss_index);
    if (rss && rss_index >= 0) sources[rss_index].precision = 0.0f;
#endif
}

void sensors_run(void* state) {
    (void)state;
    float fresh_sum = 0.0f;
    int fresh_count = 0;
    PortManager* pm = get_port_manager();
    int from_port = port_find(pm, "sensors");   /* -1 (system) when unregistered */
    for (int i = 0; i < sensors_state.count; i++) {
        SensorSource* src = &sources[i];
        if (!src->has_source) continue;
        float v = src->read_fn(src->ctx);
        sensors_state.sensors[i].value = v;
        sensors_state.sensors[i].last_updated = clock_now_ms();
        /* Feed the homeostatic layer: the sensor's accumulator
         * tracks its reading level and leaks toward 0 when the
         * sensor goes quiet — staleness made visible. Values are
         * only what was measured (accumulators.h). Creation is
         * lazy: registry init order runs sensors_init before
         * accumulators_init (which memsets), so register-time
         * creation alone would be wiped. */
        ensure_sensor_accumulator(sensors_state.sensors[i].name);
        accumulator_add(sensors_state.sensors[i].name,
                        v - accumulator_get(sensors_state.sensors[i].name));
        fresh_sum += v;
        fresh_count++;
        for (int k = 0; k < src->sub_count; k++) {
            if (fabsf(v - src->sub_last_value[k]) >= src->sub_threshold[k]) {
                port_send(pm, from_port, src->sub_port[k], &v, sizeof(v), MSG_NOTIFY);
                src->sub_last_value[k] = v;
            }
        }
        /* Milestone B: one typed observation per freshly-read sensor,
         * after the float sends, so a typed-send failure can never
         * delay Milestone A's delivery. Sent only while the harness
         * has verified the cognition handler (readiness mirror, set
         * by the harness). A failed send is dropped, never retried,
         * never blocking, and never logged per-send; the seq gap
         * makes it visible at the receiver, and the queue's own drop
         * counter (port_dropped) counts it. */
        if (cognition_observations_ready) {
            int cog_port = port_find(pm, "cognition");
            if (cog_port >= 0) {
                Observation obs;
                obs.magic = OBSERVATION_MAGIC;
                obs.seq = ++observation_seq[i];
                obs.measured_ms = sensors_state.sensors[i].last_updated;
                safe_strcpy(obs.source, sensors_state.sensors[i].name,
                            sizeof(obs.source));
                obs.sensor_id = sensors_state.sensors[i].id;
                obs.modality = OBS_SENSOR;
                obs.value = v;
                obs.precision = src->precision;
                (void)port_send(pm, from_port, cog_port, &obs, sizeof(obs),
                                MSG_OBSERVATION);
            }
        }
    }
    /* sense tracks the average of FRESH readings only. When nothing
     * was read, sense is left alone — no fabricated average. */
    if (fresh_count > 0) {
        sense_update_value(fresh_sum / (float)fresh_count);
    }
}


int sensors_handle_message(const Message* msg) {
    uint32_t magic = 0;
    if (!msg || msg->type != MSG_TIMER || msg->size != sizeof(magic)) {
        return -1;
    }
    memcpy(&magic, msg->data, sizeof(magic));
    return magic == SENSORS_TIMER_MAGIC ? 0 : -1;
}

void sensors_cleanup(void* state) {
    (void)state;
}

agi_status sensor_register(const char* name, int type, SensorReadFn read_fn, void* ctx) {
    if (!name || name[0] == '\0' || strlen(name) >= 32 || !read_fn) {
        return AGI_REPORT(AGI_ERR_INVALID, "sensor_register: bad name or read_fn");
    }
    for (int i = 0; i < sensors_state.count; i++) {
        if (strcmp(sensors_state.sensors[i].name, name) == 0) {
            sources[i].read_fn = read_fn;
            sources[i].ctx = ctx;
            sources[i].has_source = 1;
            return AGI_OK;   /* re-registering updates the source */
        }
    }
    if (sensors_state.count >= 8) {
        return AGI_REPORT(AGI_ERR_FULL, "sensor_register: sensor table full");
    }
    int idx = sensors_state.count;
    int max_id = 0;
    for (int i = 0; i < sensors_state.count; i++) {
        if (sensors_state.sensors[i].id > max_id) max_id = sensors_state.sensors[i].id;
    }
    Sensor* s = &sensors_state.sensors[idx];
    memset(s, 0, sizeof(*s));
    s->id = max_id + 1;
    strncpy(s->name, name, sizeof(s->name) - 1);
    s->name[sizeof(s->name) - 1] = '\0';
    s->type = type;
    memset(&sources[idx], 0, sizeof(SensorSource));
    sources[idx].read_fn = read_fn;
    sources[idx].ctx = ctx;
    sources[idx].precision = 1.0f;
    sources[idx].has_source = 1;
    sensors_state.count++;
    ensure_sensor_accumulator(name);
    return AGI_OK;
}

int sensor_id_by_name(const char* name) {
    if (!name) return -1;
    for (int i = 0; i < sensors_state.count; i++) {
        if (strcmp(sensors_state.sensors[i].name, name) == 0) {
            return sensors_state.sensors[i].id;
        }
    }
    return -1;
}

agi_status sensor_read(int id, float* value_out, int64_t* timestamp_ms_out, float* precision_out) {
    int idx = -1;
    Sensor* s = find_sensor(id, &idx);
    if (!s || idx < 0) {
        return AGI_REPORT(AGI_ERR_NOT_FOUND, "sensor_read: unknown sensor id");
    }
    SensorSource* src = &sources[idx];
    if (!src->has_source) {
        if (value_out) *value_out = s->value;
        if (timestamp_ms_out) *timestamp_ms_out = s->last_updated;
        if (precision_out) *precision_out = 0.0f;
        return AGI_REPORT(AGI_ERR_STATE, "sensor_read: no source attached");
    }
    float v = src->read_fn(src->ctx);
    s->value = v;
    s->last_updated = clock_now_ms();
    if (value_out) *value_out = v;
    if (timestamp_ms_out) *timestamp_ms_out = s->last_updated;
    if (precision_out) *precision_out = src->precision;
    return AGI_OK;
}

agi_status sensor_subscribe(int id, int port, float change_threshold) {
    int idx = -1;
    Sensor* s = find_sensor(id, &idx);
    if (!s || idx < 0) {
        return AGI_REPORT(AGI_ERR_NOT_FOUND, "sensor_subscribe: unknown sensor id");
    }
    if (port < 0 || change_threshold < 0.0f) {
        return AGI_REPORT(AGI_ERR_INVALID, "sensor_subscribe: bad port or threshold");
    }
    SensorSource* src = &sources[idx];
    if (src->sub_count >= SENSOR_MAX_SUBSCRIPTIONS) {
        return AGI_REPORT(AGI_ERR_FULL, "sensor_subscribe: subscription table full");
    }
    int k = src->sub_count++;
    src->sub_port[k] = port;
    src->sub_threshold[k] = change_threshold;
    src->sub_last_value[k] = s->value;
    return AGI_OK;
}

agi_status sensor_set_precision(int id, float precision) {
    int idx = -1;
    Sensor* s = find_sensor(id, &idx);
    if (!s || idx < 0) {
        return AGI_REPORT(AGI_ERR_NOT_FOUND, "sensor_set_precision: unknown sensor id");
    }
    if (precision < 0.0f) precision = 0.0f;
    if (precision > 1.0f) precision = 1.0f;
    sources[idx].precision = precision;
    return AGI_OK;
}

void sensors_watch_port(int port) {
    watched_port = port;
}

agi_status sensors_register_stdin(void) {
    return sensor_register("stdin_line", 102, stdin_read, NULL);
}

const char* sensors_last_stdin_line(void) {
    return stdin_line;
}

SensorsState* sensors_module_state(void) {
    return &sensors_state;
}

Module* sensors_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "sensors", &sensors_state, sensors_init, sensors_run, sensors_cleanup);
    }
    return &m;
}
