#include "observability.h"
#include "memory_safety.h"

#include <stdio.h>
#include <string.h>

static const uint64_t kBounds[OBS_HISTOGRAM_BUCKETS - 1] = {
    1, 5, 10, 25, 50, 100, 250, 500, 1000, 5000
};

static bool text_ok(const char *s, size_t cap) {
    size_t n, i;
    if (!s) return false;
    n = strlen(s);
    if (n == 0 || n >= cap) return false;
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20 || c == 0x7f || c == ',') return false;
    }
    return true;
}

static bool severity_ok(ObsSeverity s) {
    return s == OBS_DEBUG || s == OBS_INFO || s == OBS_WARN ||
           s == OBS_ERROR || s == OBS_CRITICAL;
}

void observability_init(Observability *obs) {
    if (!obs) return;
    memset(obs, 0, sizeof(*obs));
    obs->next_seq = 1;
}

uint64_t observability_emit(Observability *obs, uint64_t tick_ms,
                            ObsSeverity severity, const char *source,
                            int32_t code, int64_t value,
                            const char *message) {
    ObsEvent *e;
    size_t idx;
    if (!obs || !severity_ok(severity) ||
        !text_ok(source, OBS_SOURCE_TEXT) ||
        !text_ok(message, OBS_MESSAGE_TEXT))
        return 0;
    if (obs->have_tick && tick_ms < obs->last_tick_ms) return 0;
    if (obs->retained < OBS_MAX_EVENTS) {
        idx = (obs->head + obs->retained) % OBS_MAX_EVENTS;
        obs->retained++;
    } else {
        idx = obs->head;
        obs->head = (obs->head + 1) % OBS_MAX_EVENTS;
        obs->dropped++;
    }
    e = &obs->events[idx];
    memset(e, 0, sizeof(*e));
    e->seq = obs->next_seq++;
    e->tick_ms = tick_ms;
    e->severity = severity;
    safe_strcpy(e->source, source, sizeof(e->source));
    e->code = code;
    e->value = value;
    safe_strcpy(e->message, message, sizeof(e->message));
    obs->total_emitted++;
    obs->last_tick_ms = tick_ms;
    obs->have_tick = true;
    return e->seq;
}

size_t observability_query(const Observability *obs, uint64_t since_seq,
                           ObsSeverity min_severity, const char *source,
                           ObsEvent *out, size_t cap) {
    size_t i, matches = 0;
    if (!obs || !severity_ok(min_severity) || (cap > 0 && !out) ||
        (source && !text_ok(source, OBS_SOURCE_TEXT)))
        return (size_t)-1;
    for (i = 0; i < obs->retained; i++) {
        const ObsEvent *e =
            &obs->events[(obs->head + i) % OBS_MAX_EVENTS];
        if (e->seq < since_seq || e->severity < min_severity) continue;
        if (source && strcmp(e->source, source) != 0) continue;
        if (matches < cap) out[matches] = *e;
        matches++;
    }
    return matches;
}

static ObsMetric *metric_find(Observability *obs, const char *name) {
    size_t i;
    for (i = 0; i < obs->metric_count; i++)
        if (strcmp(obs->metrics[i].name, name) == 0)
            return &obs->metrics[i];
    return NULL;
}

static ObsMetric *metric_create(Observability *obs, const char *name,
                                ObsMetricKind kind) {
    ObsMetric *m;
    if (obs->metric_count >= OBS_MAX_COUNTERS) return NULL;
    m = &obs->metrics[obs->metric_count++];
    memset(m, 0, sizeof(*m));
    safe_strcpy(m->name, name, sizeof(m->name));
    m->kind = kind;
    return m;
}

bool observability_counter_add(Observability *obs, const char *name,
                               int64_t delta) {
    ObsMetric *m;
    if (!obs || !text_ok(name, OBS_NAME_TEXT)) return false;
    m = metric_find(obs, name);
    if (m && m->kind != OBS_COUNTER) return false;
    if (m) {
        if ((delta > 0 && m->value > INT64_MAX - delta) ||
            (delta < 0 && m->value < INT64_MIN - delta))
            return false;
    } else {
        m = metric_create(obs, name, OBS_COUNTER);
        if (!m) return false;
    }
    m->value += delta;
    m->updates++;
    return true;
}

bool observability_gauge_set(Observability *obs, const char *name,
                             int64_t value) {
    ObsMetric *m;
    if (!obs || !text_ok(name, OBS_NAME_TEXT)) return false;
    m = metric_find(obs, name);
    if (m && m->kind != OBS_GAUGE) return false;
    if (!m) {
        m = metric_create(obs, name, OBS_GAUGE);
        if (!m) return false;
    }
    m->value = value;
    m->updates++;
    return true;
}

bool observability_metric_get(const Observability *obs, const char *name,
                              ObsMetric *out) {
    size_t i;
    if (!obs || !out || !text_ok(name, OBS_NAME_TEXT)) return false;
    for (i = 0; i < obs->metric_count; i++) {
        if (strcmp(obs->metrics[i].name, name) == 0) {
            *out = obs->metrics[i];
            return true;
        }
    }
    return false;
}

bool observability_latency_observe(Observability *obs, uint64_t ms) {
    size_t b = 0;
    if (!obs) return false;
    if (obs->hist_sum_ms > UINT64_MAX - ms) return false;
    while (b < OBS_HISTOGRAM_BUCKETS - 1 && ms > kBounds[b]) b++;
    obs->hist_buckets[b]++;
    if (obs->hist_count == 0 || ms < obs->hist_min_ms)
        obs->hist_min_ms = ms;
    if (obs->hist_count == 0 || ms > obs->hist_max_ms)
        obs->hist_max_ms = ms;
    obs->hist_count++;
    obs->hist_sum_ms += ms;
    return true;
}

bool observability_latency_mean_milli(const Observability *obs,
                                      uint64_t *out) {
    uint64_t q, r;
    if (!obs || !out || obs->hist_count == 0) return false;
    q = obs->hist_sum_ms / obs->hist_count;
    r = obs->hist_sum_ms % obs->hist_count;
    if (q > UINT64_MAX / 1000) return false;
    *out = q * 1000 + (r * 1000) / obs->hist_count;
    return true;
}

bool observability_latency_percentile_bound(const Observability *obs,
                                            unsigned p, uint64_t *out) {
    uint64_t need, seen = 0;
    size_t b;
    if (!obs || !out || p == 0 || p > 100 || obs->hist_count == 0)
        return false;
    need = (obs->hist_count * p + 99) / 100;
    if (need == 0) need = 1;
    for (b = 0; b < OBS_HISTOGRAM_BUCKETS; b++) {
        seen += obs->hist_buckets[b];
        if (seen >= need) {
            *out = (b < OBS_HISTOGRAM_BUCKETS - 1) ? kBounds[b]
                                                   : UINT64_MAX;
            return true;
        }
    }
    return false; /* unreachable: buckets sum to hist_count */
}

bool observability_health(const Observability *obs, ObsHealth *out) {
    ObsHealth h;
    size_t i;
    if (!obs || !out) return false;
    memset(&h, 0, sizeof(h));
    h.total_emitted = obs->total_emitted;
    h.retained = obs->retained;
    h.dropped = obs->dropped;
    if (obs->retained > 0) {
        h.oldest_seq = obs->events[obs->head].seq;
        h.newest_seq =
            obs->events[(obs->head + obs->retained - 1) %
                        OBS_MAX_EVENTS].seq;
    }
    for (i = 0; i < obs->retained; i++) {
        const ObsEvent *e =
            &obs->events[(obs->head + i) % OBS_MAX_EVENTS];
        h.by_severity[e->severity]++;
    }
    if (obs->retained > 0)
        h.error_rate_per_mille =
            (h.by_severity[OBS_ERROR] + h.by_severity[OBS_CRITICAL]) *
            1000 / obs->retained;
    h.metric_count = obs->metric_count;
    h.hist_count = obs->hist_count;
    *out = h;
    return true;
}

static uint64_t fnv(uint64_t h, const void *data, size_t n) {
    const unsigned char *p = (const unsigned char *)data;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t observability_digest(const Observability *obs) {
    uint64_t h = 1469598103934665603ULL;
    size_t i;
    if (!obs) return 0;
    h = fnv(h, &obs->total_emitted, sizeof(obs->total_emitted));
    h = fnv(h, &obs->dropped, sizeof(obs->dropped));
    for (i = 0; i < obs->retained; i++) {
        const ObsEvent *e =
            &obs->events[(obs->head + i) % OBS_MAX_EVENTS];
        h = fnv(h, &e->seq, sizeof(e->seq));
        h = fnv(h, &e->tick_ms, sizeof(e->tick_ms));
        h = fnv(h, &e->severity, sizeof(e->severity));
        h = fnv(h, e->source, strlen(e->source));
        h = fnv(h, &e->code, sizeof(e->code));
        h = fnv(h, &e->value, sizeof(e->value));
        h = fnv(h, e->message, strlen(e->message));
    }
    for (i = 0; i < obs->metric_count; i++) {
        h = fnv(h, obs->metrics[i].name, strlen(obs->metrics[i].name));
        h = fnv(h, &obs->metrics[i].kind, sizeof(obs->metrics[i].kind));
        h = fnv(h, &obs->metrics[i].value,
                sizeof(obs->metrics[i].value));
        h = fnv(h, &obs->metrics[i].updates,
                sizeof(obs->metrics[i].updates));
    }
    h = fnv(h, obs->hist_buckets, sizeof(obs->hist_buckets));
    h = fnv(h, &obs->hist_sum_ms, sizeof(obs->hist_sum_ms));
    return h;
}

const char *observability_severity_name(ObsSeverity severity) {
    switch (severity) {
    case OBS_DEBUG: return "DEBUG";
    case OBS_INFO: return "INFO";
    case OBS_WARN: return "WARN";
    case OBS_ERROR: return "ERROR";
    case OBS_CRITICAL: return "CRITICAL";
    }
    return NULL;
}

size_t observability_export_csv(const Observability *obs, char *out,
                                size_t cap) {
    static const char header[] =
        "seq,tick_ms,severity,source,code,value\n";
    size_t needed = sizeof(header) - 1, i, pos;
    if (!obs || (cap > 0 && !out)) return 0;
    for (i = 0; i < obs->retained; i++) {
        const ObsEvent *e =
            &obs->events[(obs->head + i) % OBS_MAX_EVENTS];
        int n = snprintf(NULL, 0, "%llu,%llu,%s,%s,%d,%lld\n",
                         (unsigned long long)e->seq,
                         (unsigned long long)e->tick_ms,
                         observability_severity_name(e->severity),
                         e->source, (int)e->code,
                         (long long)e->value);
        if (n < 0) return 0;
        needed += (size_t)n;
    }
    if (cap <= needed) return needed;
    memcpy(out, header, sizeof(header) - 1);
    pos = sizeof(header) - 1;
    for (i = 0; i < obs->retained; i++) {
        const ObsEvent *e =
            &obs->events[(obs->head + i) % OBS_MAX_EVENTS];
        int n = snprintf(out + pos, cap - pos,
                         "%llu,%llu,%s,%s,%d,%lld\n",
                         (unsigned long long)e->seq,
                         (unsigned long long)e->tick_ms,
                         observability_severity_name(e->severity),
                         e->source, (int)e->code,
                         (long long)e->value);
        if (n < 0) return 0;
        pos += (size_t)n;
    }
    return needed;
}
