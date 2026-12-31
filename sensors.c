#include "sensors.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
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
    /* Perception conditioning + statistics (lane AF). */
    SensorConditioning conditioning;
    float median_window[3]; /* last accepted calibrated samples */
    int median_count;
    SensorStats stats;
    double stats_sum;       /* sum of delivered values, for the mean */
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

/* Handler tranche 3: outcome of the last sampling pass, and the
 * coalescing flag that stops the kernel's post-activation
 * sensors_run() from sampling a second time for one timer/command
 * activation. Set by the handler after it samples; consumed by the
 * next sensors_run(). */
static SensorsSampleSummary last_sample_summary = {0};
static int handler_sample_coalesce = 0;

void sensors_last_sample_summary(SensorsSampleSummary* summary_out) {
    if (summary_out) *summary_out = last_sample_summary;
}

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

static void conditioning_defaults(SensorConditioning* cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->scale = 1.0f;
}

static void source_reset_conditioning(SensorSource* src) {
    conditioning_defaults(&src->conditioning);
    src->median_count = 0;
    memset(&src->stats, 0, sizeof(src->stats));
    src->stats_sum = 0.0;
}

/* One conditioned sample. On acceptance *value_out is the delivered
 * value and the sensor's value/last_updated advance. On rejection
 * the sensor state is preserved exactly, the reject is counted, and
 * AGI_ERR_STATE is returned. */
static agi_status sample_sensor(int idx, float* value_out) {
    SensorSource* src = &sources[idx];
    Sensor* sensor = &sensors_state.sensors[idx];
    float raw = src->read_fn(src->ctx);
    if (!isfinite(raw)) {
        src->stats.rejected_nonfinite++;
        src->stats.consecutive_rejects++;
        return AGI_ERR_STATE;
    }
    double calibrated = (double)raw * (double)src->conditioning.scale +
                        (double)src->conditioning.offset;
    if (!isfinite(calibrated)) {
        src->stats.rejected_nonfinite++;
        src->stats.consecutive_rejects++;
        return AGI_ERR_STATE;
    }
    if (src->conditioning.has_range &&
        (calibrated < (double)src->conditioning.range_min ||
         calibrated > (double)src->conditioning.range_max)) {
        src->stats.rejected_range++;
        src->stats.consecutive_rejects++;
        return AGI_ERR_STATE;
    }
    float value = (float)calibrated;
    /* A finite double can still overflow when narrowed to the public
     * float measurement type. Reject it before filtering or delivery. */
    if (!isfinite(value)) {
        src->stats.rejected_nonfinite++;
        src->stats.consecutive_rejects++;
        return AGI_ERR_STATE;
    }
    if (src->conditioning.median_filter) {
        if (src->median_count < 3) {
            src->median_window[src->median_count++] = value;
        } else {
            src->median_window[0] = src->median_window[1];
            src->median_window[1] = src->median_window[2];
            src->median_window[2] = value;
        }
        if (src->median_count == 3) {
            float a = src->median_window[0];
            float b = src->median_window[1];
            float d = src->median_window[2];
            value = a < b ? (b < d ? b : (a < d ? d : a))
                          : (a < d ? a : (b < d ? d : b));
        }
    }
    int64_t now = clock_now_ms();
    sensor->value = value;
    sensor->last_updated = now;
    if (src->stats.accepted == 0 || value < src->stats.min_value)
        src->stats.min_value = value;
    if (src->stats.accepted == 0 || value > src->stats.max_value)
        src->stats.max_value = value;
    src->stats.accepted++;
    src->stats.consecutive_rejects = 0;
    src->stats.last_accepted_ms = now;
    src->stats_sum += (double)value;
    src->stats.mean_value =
        (float)(src->stats_sum / (double)src->stats.accepted);
    if (value_out) *value_out = value;
    return AGI_OK;
}

static agi_status configure_range(const char* name, float range_min,
                                  float range_max) {
    int id = sensor_id_by_name(name);
    if (id < 0) return AGI_ERR_NOT_FOUND;
    SensorConditioning cfg;
    conditioning_defaults(&cfg);
    cfg.has_range = 1;
    cfg.range_min = range_min;
    cfg.range_max = range_max;
    return sensor_configure(id, &cfg);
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
    memset(&last_sample_summary, 0, sizeof(last_sample_summary));
    handler_sample_coalesce = 0;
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
    /* Built-ins are counts/sizes: a negative reading is a fault,
     * never a measurement. Upper bounds are generous sanity caps. */
    (void)configure_range("port_queue_depth", 0.0f, 1.0e7f);
    (void)configure_range("process_rss_kb", 0.0f, 1.0e12f);
    (void)configure_range("port_drops_total", 0.0f, 1.0e12f);
#ifdef _WIN32
    int rss_index = -1;
    Sensor* rss = find_sensor(5, &rss_index);
    if (rss && rss_index >= 0) sources[rss_index].precision = 0.0f;
#endif
}

/* Publish one accepted (conditioned) reading: homeostatic
 * accumulator, threshold subscribers, typed observation. Returns
 * the value so callers can maintain the fresh-reading average. */
static float publish_accepted(int i, float v, PortManager* pm,
                              int from_port,
                              SensorsSampleSummary* summary) {
    SensorSource* src = &sources[i];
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
    for (int k = 0; k < src->sub_count; k++) {
        if (fabsf(v - src->sub_last_value[k]) >= src->sub_threshold[k]) {
            if (port_send(pm, from_port, src->sub_port[k], &v,
                          sizeof(v), MSG_NOTIFY) == 0) {
                summary->notified++;
            }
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
            if (port_send(pm, from_port, cog_port, &obs, sizeof(obs),
                          MSG_OBSERVATION) == 0) {
                summary->observations++;
            }
        }
    }
    return v;
}

/* Sample one source through conditioning and publish on accept.
 * Rejected samples reach nobody: no accumulator, no subscriber,
 * no observation, no sense average; the reject is counted in the
 * sensor statistics. Returns 1 accepted, 0 rejected. */
static int sample_and_publish_one(int i, PortManager* pm, int from_port,
                                  SensorsSampleSummary* summary,
                                  float* fresh_sum) {
    float v;
    summary->sampled++;
    if (sample_sensor(i, &v) != AGI_OK) {
        summary->rejected++;
        return 0;
    }
    summary->accepted++;
    *fresh_sum += publish_accepted(i, v, pm, from_port, summary);
    return 1;
}

static void sample_and_publish_all(void) {
    SensorsSampleSummary summary = {0};
    float fresh_sum = 0.0f;
    int fresh_count = 0;
    PortManager* pm = get_port_manager();
    int from_port = port_find(pm, "sensors");   /* -1 (system) when unregistered */
    for (int i = 0; i < sensors_state.count; i++) {
        if (!sources[i].has_source) continue;
        fresh_count += sample_and_publish_one(i, pm, from_port,
                                              &summary, &fresh_sum);
    }
    /* sense tracks the average of FRESH readings only. When nothing
     * was read, sense is left alone — no fabricated average. */
    if (fresh_count > 0) {
        sense_update_value(fresh_sum / (float)fresh_count);
    }
    last_sample_summary = summary;
}

void sensors_run(void* state) {
    (void)state;
    /* Coalesce the kernel's post-activation run: the handler
     * already sampled for this activation, so sampling again
     * would double-count statistics and double-publish. */
    if (handler_sample_coalesce) {
        handler_sample_coalesce = 0;
        return;
    }
    sample_and_publish_all();
}

int sensors_handle_message(const Message* msg) {
    if (!msg) return -1;
    if (msg->type == MSG_TIMER) {
        uint32_t magic = 0;
        if (msg->size != sizeof(magic)) return -1;
        memcpy(&magic, msg->data, sizeof(magic));
        if (magic != SENSORS_TIMER_MAGIC) return -1;
        sample_and_publish_all();
        handler_sample_coalesce = 1;
        return 0;
    }
    if (msg->type == MSG_REQUEST) {
        SensorsCommand cmd;
        if (msg->size != sizeof(cmd)) return -1;
        memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != SENSORS_COMMAND_MAGIC || msg->is_remote) return -1;
        if (cmd.op == SENSORS_OP_SAMPLE_ALL) {
            sample_and_publish_all();
            handler_sample_coalesce = 1;
            proto_reply_module("sensors", msg, (int32_t)cmd.op, 0,
                               last_sample_summary.accepted, 0, NULL);
            return 0;
        }
        if (cmd.op == SENSORS_OP_SAMPLE_ONE) {
            int idx = -1;
            if (!find_sensor((int)cmd.sensor_id, &idx) || idx < 0 ||
                !sources[idx].has_source) {
                proto_reply_module("sensors", msg, (int32_t)cmd.op, -1, 0, 0, NULL);
                return -1;   /* fail closed: nothing sampled */
            }
            SensorsSampleSummary summary = {0};
            float fresh_sum = 0.0f;
            PortManager* pm = get_port_manager();
            int from_port = port_find(pm, "sensors");
            int accepted = sample_and_publish_one(idx, pm, from_port,
                                                  &summary, &fresh_sum);
            if (accepted) sense_update_value(fresh_sum);
            last_sample_summary = summary;
            /* Only an accepted activation coalesces the kernel's
             * follow-up run; a rejected command must not suppress
             * a later direct sensors_run(). */
            if (accepted) handler_sample_coalesce = 1;
            proto_reply_module("sensors", msg, (int32_t)cmd.op, accepted ? 0 : -1,
                               summary.accepted, 0,
                               sensors_state.sensors[idx].name);
            return accepted ? 0 : -1;
        }
        proto_reply_module("sensors", msg, (int32_t)cmd.op, -1, 0, 0, NULL);
        return -1;   /* unknown op: nothing sampled */
    }
    return -1;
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
            /* A new source is a new measurement identity: prior
             * calibration/statistics described the old source. */
            source_reset_conditioning(&sources[i]);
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
    source_reset_conditioning(&sources[idx]);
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
    float v;
    if (sample_sensor(idx, &v) != AGI_OK) {
        /* Report the last accepted reading, honestly timestamped. */
        if (value_out) *value_out = s->value;
        if (timestamp_ms_out) *timestamp_ms_out = s->last_updated;
        if (precision_out) *precision_out = src->precision;
        return AGI_REPORT(AGI_ERR_STATE,
                          "sensor_read: reading rejected by conditioning");
    }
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
    if (port < 0 || !isfinite(change_threshold) ||
        change_threshold < 0.0f) {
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
    if (!isfinite(precision)) {
        return AGI_REPORT(AGI_ERR_INVALID,
                          "sensor_set_precision: non-finite precision");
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
    agi_status st = sensor_register("stdin_line", 102, stdin_read, NULL);
    if (st == AGI_OK)
        (void)configure_range("stdin_line", 0.0f, (float)SENSOR_STDIN_LINE_MAX);
    return st;
}

agi_status sensor_configure(int id, const SensorConditioning* cfg) {
    int idx = -1;
    if (!find_sensor(id, &idx) || idx < 0) {
        return AGI_REPORT(AGI_ERR_NOT_FOUND, "sensor_configure: unknown sensor id");
    }
    if (!cfg || !isfinite(cfg->scale) || cfg->scale == 0.0f ||
        !isfinite(cfg->offset) ||
        (cfg->has_range && (!isfinite(cfg->range_min) ||
                            !isfinite(cfg->range_max) ||
                            cfg->range_min > cfg->range_max))) {
        return AGI_REPORT(AGI_ERR_INVALID, "sensor_configure: bad conditioning");
    }
    sources[idx].conditioning = *cfg;
    sources[idx].conditioning.has_range = cfg->has_range ? 1 : 0;
    sources[idx].conditioning.median_filter = cfg->median_filter ? 1 : 0;
    /* A new filter configuration starts a fresh window: samples
     * gathered under the old calibration are not comparable. */
    sources[idx].median_count = 0;
    return AGI_OK;
}

agi_status sensor_conditioning(int id, SensorConditioning* cfg_out) {
    int idx = -1;
    if (!find_sensor(id, &idx) || idx < 0) {
        return AGI_REPORT(AGI_ERR_NOT_FOUND,
                          "sensor_conditioning: unknown sensor id");
    }
    if (!cfg_out) {
        return AGI_REPORT(AGI_ERR_INVALID, "sensor_conditioning: NULL out");
    }
    *cfg_out = sources[idx].conditioning;
    return AGI_OK;
}

agi_status sensor_stats(int id, SensorStats* stats_out) {
    int idx = -1;
    if (!find_sensor(id, &idx) || idx < 0) {
        return AGI_REPORT(AGI_ERR_NOT_FOUND, "sensor_stats: unknown sensor id");
    }
    if (!stats_out) {
        return AGI_REPORT(AGI_ERR_INVALID, "sensor_stats: NULL out");
    }
    *stats_out = sources[idx].stats;
    return AGI_OK;
}

agi_status sensor_health(int id, int64_t now_ms, int64_t stale_after_ms,
                         SensorHealth* health_out) {
    int idx = -1;
    if (!find_sensor(id, &idx) || idx < 0) {
        return AGI_REPORT(AGI_ERR_NOT_FOUND, "sensor_health: unknown sensor id");
    }
    if (!health_out || stale_after_ms <= 0) {
        return AGI_REPORT(AGI_ERR_INVALID, "sensor_health: bad argument");
    }
    SensorSource* src = &sources[idx];
    if (src->stats.accepted > 0 && now_ms < src->stats.last_accepted_ms) {
        return AGI_REPORT(AGI_ERR_INVALID, "sensor_health: clock regression");
    }
    if (!src->has_source ||
        (src->stats.accepted == 0 && src->stats.consecutive_rejects == 0)) {
        *health_out = SENSOR_HEALTH_UNKNOWN;
    } else if (src->stats.consecutive_rejects >= 3 ||
               src->stats.accepted == 0) {
        *health_out = SENSOR_HEALTH_FAULT;
    } else if (now_ms - src->stats.last_accepted_ms > stale_after_ms) {
        *health_out = SENSOR_HEALTH_STALE;
    } else {
        *health_out = SENSOR_HEALTH_FRESH;
    }
    return AGI_OK;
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
