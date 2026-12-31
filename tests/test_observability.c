#include "../observability.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static Observability obs;

int main(void) {
    ObsEvent out[8];
    ObsMetric m;
    ObsHealth h;
    uint64_t v;
    char csv[4096];
    size_t need;
    int i;

    observability_init(&obs);
    assert(observability_health(&obs, &h));
    assert(h.total_emitted == 0 && h.retained == 0 &&
           h.oldest_seq == 0 && h.error_rate_per_mille == 0);
    assert(!observability_latency_mean_milli(&obs, &v));
    assert(!observability_latency_percentile_bound(&obs, 50, &v));

    /* Emit + query filters, oldest first. */
    assert(observability_emit(&obs, 100, OBS_INFO, "bus", 1, 7,
                              "node joined") == 1);
    assert(observability_emit(&obs, 100, OBS_WARN, "bus", 2, 0,
                              "route stale") == 2);
    assert(observability_emit(&obs, 150, OBS_ERROR, "kg", 3, -1,
                              "consult failed") == 3);
    assert(observability_query(&obs, 1, OBS_DEBUG, NULL, out, 8) == 3);
    assert(out[0].seq == 1 && out[2].seq == 3);
    assert(observability_query(&obs, 2, OBS_WARN, NULL, out, 8) == 2);
    assert(observability_query(&obs, 1, OBS_DEBUG, "bus", out, 8) == 2);
    /* Truncation is visible: total returned exceeds cap. */
    assert(observability_query(&obs, 1, OBS_DEBUG, NULL, out, 2) == 3);
    assert(out[1].seq == 2);
    assert(observability_query(&obs, 1, (ObsSeverity)9, NULL, out, 8) ==
           (size_t)-1);

    /* Rejections leave state untouched: tick regression, bad text. */
    assert(observability_emit(&obs, 149, OBS_INFO, "bus", 0, 0,
                              "backwards") == 0);
    assert(observability_emit(&obs, 150, OBS_INFO, "", 0, 0, "x") == 0);
    assert(observability_emit(&obs, 150, OBS_INFO, "bus", 0, 0,
                              "has,comma") == 0);
    assert(observability_health(&obs, &h) && h.total_emitted == 3 &&
           h.dropped == 0);
    assert(h.by_severity[OBS_INFO] == 1 &&
           h.by_severity[OBS_ERROR] == 1);
    assert(h.error_rate_per_mille == 333); /* 1 of 3 retained */

    /* Counters/gauges: kind fixed, overflow rejects untouched. */
    assert(observability_counter_add(&obs, "denials", 5));
    assert(observability_counter_add(&obs, "denials", -2));
    assert(observability_metric_get(&obs, "denials", &m));
    assert(m.kind == OBS_COUNTER && m.value == 3 && m.updates == 2);
    assert(!observability_gauge_set(&obs, "denials", 9));
    assert(observability_gauge_set(&obs, "queue_depth", 42));
    assert(!observability_counter_add(&obs, "queue_depth", 1));
    assert(observability_counter_add(&obs, "big", INT64_MAX));
    assert(!observability_counter_add(&obs, "big", 1));
    assert(observability_metric_get(&obs, "big", &m) &&
           m.value == INT64_MAX);
    assert(!observability_metric_get(&obs, "missing", &m));

    /* Histogram: exact buckets, mean, percentile bounds. */
    assert(observability_latency_observe(&obs, 3));
    assert(observability_latency_observe(&obs, 40));
    assert(observability_latency_observe(&obs, 40));
    assert(observability_latency_observe(&obs, 9000));
    assert(observability_latency_mean_milli(&obs, &v));
    assert(v == (9083ULL * 1000) / 4);
    assert(observability_latency_percentile_bound(&obs, 50, &v) &&
           v == 50);
    assert(observability_latency_percentile_bound(&obs, 100, &v) &&
           v == UINT64_MAX);
    assert(!observability_latency_percentile_bound(&obs, 0, &v));
    assert(!observability_latency_percentile_bound(&obs, 101, &v));

    /* Digest deterministic; changes with history. */
    {
        uint64_t d1 = observability_digest(&obs);
        assert(d1 != 0 && d1 == observability_digest(&obs));
        assert(observability_emit(&obs, 200, OBS_CRITICAL, "kg", 9, 0,
                                  "boom") == 4);
        assert(observability_digest(&obs) != d1);
    }

    /* CSV: needed size first, no partial write. */
    need = observability_export_csv(&obs, NULL, 0);
    assert(need > 0);
    memset(csv, 'X', sizeof(csv));
    assert(observability_export_csv(&obs, csv, need) == need);
    assert(csv[0] == 'X'); /* untouched when cap <= needed */
    assert(observability_export_csv(&obs, csv, sizeof(csv)) == need);
    assert(strncmp(csv, "seq,tick_ms,severity,source,code,value\n",
                   39) == 0);
    assert(strstr(csv, "4,200,CRITICAL,kg,9,0\n") != NULL);

    /* Ring overwrite: dropped counted exactly, seq never reused. */
    observability_init(&obs);
    for (i = 0; i < OBS_MAX_EVENTS + 10; i++)
        assert(observability_emit(&obs, (uint64_t)i, OBS_INFO, "s",
                                  i, i, "tick") == (uint64_t)(i + 1));
    assert(observability_health(&obs, &h));
    assert(h.retained == OBS_MAX_EVENTS && h.dropped == 10 &&
           h.total_emitted == OBS_MAX_EVENTS + 10);
    assert(h.oldest_seq == 11 &&
           h.newest_seq == OBS_MAX_EVENTS + 10);
    assert(observability_query(&obs, 1, OBS_DEBUG, NULL, out, 8) ==
           OBS_MAX_EVENTS);
    assert(out[0].seq == 11);

    printf("test_observability: OK\n");
    return 0;
}
