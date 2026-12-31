#ifndef OBSERVABILITY_H
#define OBSERVABILITY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Unified observability surface (lane BH).
 *
 * Infrastructure beside node_bus/platonic/rsi_loop/knowledge_base:
 * not a registered module, no production caller yet. It gives every
 * subsystem one truthful place to record what happened, instead of
 * each module inventing its own counters and logs:
 *
 *  - a bounded structured-event ring with monotonic sequence numbers;
 *    overwriting the oldest event is counted exactly as dropped,
 *    never silent;
 *  - named counters and gauges (kind is fixed at first use; mixing
 *    kinds, overflow, and a full table reject with state untouched);
 *  - a latency histogram with exact bucket counts and bucket-upper-
 *    bound percentiles (labelled as bounds, not exact percentiles);
 *  - a health summary derived only from retained events, so its
 *    error rate is honestly scoped to what is still in the ring;
 *  - a deterministic digest and CSV export of retained events.
 *
 * Time is caller-supplied monotonic milliseconds; a tick regression
 * rejects. Names/messages are never truncated, so distinct names
 * cannot silently collide. All operations fail closed: on rejection
 * state and outputs are untouched. */

#define OBS_MAX_EVENTS 512
#define OBS_MAX_COUNTERS 128
#define OBS_SOURCE_TEXT 32
#define OBS_MESSAGE_TEXT 96
#define OBS_NAME_TEXT 48
#define OBS_HISTOGRAM_BUCKETS 11

typedef enum {
    OBS_DEBUG = 0,
    OBS_INFO,
    OBS_WARN,
    OBS_ERROR,
    OBS_CRITICAL
} ObsSeverity;

typedef struct {
    uint64_t seq;      /* starts at 1, never reused */
    uint64_t tick_ms;  /* caller monotonic clock, nondecreasing */
    ObsSeverity severity;
    char source[OBS_SOURCE_TEXT];
    int32_t code;      /* producer-defined, may be 0 */
    int64_t value;     /* producer-defined payload */
    char message[OBS_MESSAGE_TEXT];
} ObsEvent;

typedef enum { OBS_COUNTER = 0, OBS_GAUGE } ObsMetricKind;

typedef struct {
    char name[OBS_NAME_TEXT];
    ObsMetricKind kind;
    int64_t value;
    uint64_t updates;
} ObsMetric;

typedef struct {
    ObsEvent events[OBS_MAX_EVENTS];
    size_t head;          /* index of oldest retained event */
    size_t retained;
    uint64_t next_seq;
    uint64_t total_emitted;
    uint64_t dropped;     /* overwritten before being read out */
    uint64_t last_tick_ms;
    bool have_tick;
    ObsMetric metrics[OBS_MAX_COUNTERS];
    size_t metric_count;
    uint64_t hist_buckets[OBS_HISTOGRAM_BUCKETS];
    uint64_t hist_count;
    uint64_t hist_sum_ms;
    uint64_t hist_min_ms;
    uint64_t hist_max_ms;
} Observability;

typedef struct {
    uint64_t total_emitted;
    uint64_t retained;
    uint64_t dropped;
    uint64_t oldest_seq;  /* 0 when empty */
    uint64_t newest_seq;  /* 0 when empty */
    uint64_t by_severity[5]; /* retained events only */
    uint64_t error_rate_per_mille; /* (ERROR+CRITICAL)/retained */
    size_t metric_count;
    uint64_t hist_count;
} ObsHealth;

void observability_init(Observability *obs);

/* Append an event. Returns its sequence number, or 0 on rejection
 * (bad severity, empty/oversized source or message, tick regression).
 * Overwriting the oldest retained event increments dropped. */
uint64_t observability_emit(Observability *obs, uint64_t tick_ms,
                            ObsSeverity severity, const char *source,
                            int32_t code, int64_t value,
                            const char *message);

/* Copy retained events with seq >= since_seq, severity >=
 * min_severity, and (source == NULL or exact source match), oldest
 * first, into out[0..cap). Returns the total number matching, which
 * may exceed cap (truncation is therefore visible, never silent).
 * Invalid arguments return (size_t)-1 and write nothing. */
size_t observability_query(const Observability *obs, uint64_t since_seq,
                           ObsSeverity min_severity, const char *source,
                           ObsEvent *out, size_t cap);

/* Counters/gauges. First use fixes the kind. Overflow, kind
 * mismatch, bad name, and a full table reject (false, untouched). */
bool observability_counter_add(Observability *obs, const char *name,
                               int64_t delta);
bool observability_gauge_set(Observability *obs, const char *name,
                             int64_t value);
bool observability_metric_get(const Observability *obs, const char *name,
                              ObsMetric *out);

/* Latency histogram, bucket upper bounds in ms:
 * 1,5,10,25,50,100,250,500,1000,5000,+inf. Sum overflow rejects. */
bool observability_latency_observe(Observability *obs, uint64_t ms);
bool observability_latency_mean_milli(const Observability *obs,
                                      uint64_t *out);
/* Smallest bucket upper bound covering percentile p (1..100);
 * the +inf bucket reports UINT64_MAX. False when empty/bad p. */
bool observability_latency_percentile_bound(const Observability *obs,
                                            unsigned p, uint64_t *out);

bool observability_health(const Observability *obs, ObsHealth *out);

/* FNV-1a digest over retained events and metrics in storage order.
 * Same recorded history => same digest; not authentication. */
uint64_t observability_digest(const Observability *obs);

/* CSV of retained events: seq,tick_ms,severity,source,code,value
 * (message omitted: free text is not CSV-safe). Returns bytes needed
 * excluding NUL; writes only when cap > needed, else writes nothing
 * and returns the needed size. Invalid args return 0. */
size_t observability_export_csv(const Observability *obs, char *out,
                                size_t cap);

const char *observability_severity_name(ObsSeverity severity);

#endif
