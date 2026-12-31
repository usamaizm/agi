/* tests/kg_seed_accepted.h — seed an ACCEPTED assertion in a fixture.
 *
 * Truth hardening (2026-12-29): kg_assert_add always stores PROPOSED
 * and kg_assert_set_status refuses ACCEPTED, so a test that needs an
 * ACCEPTED premise must use the one legitimate restore path — a
 * current-format (KG v2) record loaded with kg_load, exactly like an
 * assertion that was accepted before it was written to disk.
 * Fields must not contain tab/newline/backslash (fixture strings). */
#ifndef KG_SEED_ACCEPTED_H
#define KG_SEED_ACCEPTED_H

#include "knowledge_graph.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int64_t kg_seed_accepted(const Assertion *in) {
    static uint64_t next_seed_id = 700000;
    uint64_t id = next_seed_id;
    Assertion existing;
    while (kg_assert_get(id, &existing) == 0) id++;
    next_seed_id = id + 1;
    assert(strchr(in->subject, '\t') == NULL && strchr(in->subject, '\\') == NULL);
    assert(strchr(in->predicate, '\t') == NULL && strchr(in->predicate, '\\') == NULL);
    assert(strchr(in->object, '\t') == NULL && strchr(in->object, '\\') == NULL);
    char path[] = "/tmp/agi-kg-seed-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    FILE *f = fdopen(fd, "w");
    assert(f != NULL);
    assert(fprintf(f, "# AGI-KG 2\n") >= 0);
    assert(fprintf(f,
                   "%llu\t%s\t%s\t%s\t%d\t%d\t%s\t%s\t%lld\t%.9g\t%d\t"
                   "%lld\t%lld\t%lld\t%lld\t0,0,0,0\t%s\t\n",
                   (unsigned long long)id, in->subject, in->predicate,
                   in->object, (int)in->category, (int)in->source_type,
                   in->source_id[0] ? in->source_id : "fixture",
                   in->method[0] ? in->method : "fixture",
                   (long long)in->episode_id, (double)in->confidence,
                   (int)ASSERT_ACCEPTED,
                   in->created_at ? (long long)in->created_at : (long long)time(NULL),
                   in->updated_at ? (long long)in->updated_at : (long long)time(NULL),
                   (long long)in->supersedes_id,
                   (long long)in->retracts_id,
                   in->derivation_method) >= 0);
    assert(fclose(f) == 0);
    if (kg_load(path) != 1) {
        fprintf(stderr, "kg_seed_accepted: load failed for %s %s %s\n",
                in->subject, in->predicate, in->object);
        assert(0);
    }
    assert(remove(path) == 0);
    Assertion got;
    assert(kg_assert_get(id, &got) == 0);
    assert(got.status == ASSERT_ACCEPTED);
    return (int64_t)id;
}

#endif /* KG_SEED_ACCEPTED_H */
