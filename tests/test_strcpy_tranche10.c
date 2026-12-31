/* Bounded-copy migration tranche 10 (final): the thirty-four
 * 1-site files copy through safe_strcpy; records land exact and
 * oversize input still rejects whole (never truncated into a
 * collision) with state untouched. The check-no-strcpy gate
 * ratchets the remaining baselined sites in earlier tranches. */
#include "case_range.h"
#include "consciousness.h"
#include "id.h"
#include "names.h"
#include "telemetry.h"
#include "weak.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void fill(char* buf, size_t size, char c) {
    memset(buf, c, size - 1);
    buf[size - 1] = '\0';
}

int main(void) {
    /* names: exact add, oversize rejects, no truncated alias. */
    NamesState ns;
    names_init(&ns);
    assert(names_add(&ns, "cognition", 7) == 0);
    assert(strcmp(ns.entries[0].name, "cognition") == 0);
    char long_name[72];
    fill(long_name, sizeof(long_name), 'n');
    assert(names_add(&ns, long_name, 1) == -1);
    assert(ns.count == 1);
    assert(names_find(&ns, long_name) == -1);

    /* telemetry: exact counter, oversize rejects whole. */
    TelemetryState ts;
    telemetry_init(&ts);
    assert(telemetry_inc(&ts, "messages", 3) == 0);
    assert(strcmp(ts.counters[0].name, "messages") == 0);
    assert(telemetry_get(&ts, "messages") == 3);
    char long_counter[72];
    fill(long_counter, sizeof(long_counter), 't');
    assert(telemetry_inc(&ts, long_counter, 1) == -1);
    assert(ts.counter_count == 1);

    /* id: exact prefix, oversize leaves the old prefix. */
    IdState is;
    id_init(&is);
    id_set_prefix(&is, "agi-");
    assert(strcmp(is.prefix, "agi-") == 0);
    char long_prefix[24];
    fill(long_prefix, sizeof(long_prefix), 'p');
    id_set_prefix(&is, long_prefix);
    assert(strcmp(is.prefix, "agi-") == 0);

    /* weak: exact symbol, oversize leaves state untouched. */
    WeakState ws;
    weak_init(&ws);
    weak_install(&ws, "handler_v2");
    assert(strcmp(ws.last_symbol, "handler_v2") == 0);
    assert(ws.override_count == 1);
    char long_symbol[72];
    fill(long_symbol, sizeof(long_symbol), 'w');
    weak_install(&ws, long_symbol);
    assert(strcmp(ws.last_symbol, "handler_v2") == 0);
    assert(ws.override_count == 1);

    /* case_range: fixed category literals land exact. */
    CaseRangeState crs;
    case_range_init(&crs);
    assert(strcmp(case_range_classify(&crs, 5), "digit") == 0);
    assert(strcmp(crs.last_category, "digit") == 0);
    assert(strcmp(case_range_classify(&crs, 500), "other") == 0);
    assert(strcmp(crs.last_category, "other") == 0);

    /* consciousness: fixed literal lands exact. */
    ConsciousnessState cs;
    consciousness_init(&cs);
    assert(strcmp(cs.subject_self, "I exist") == 0);

    puts("test_strcpy_tranche10: OK");
    return 0;
}
