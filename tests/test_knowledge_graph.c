#include "knowledge_graph.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

int main(void) {
    assert(kg_init() == 0);
    assert(kg_add("agent", "status", "ready") == 0);
    assert(kg_add("agent\twith-tab", "line\nfeed", "back\\slash\rreturn") == 0);
    char *value = kg_query("agent", "status", NULL);
    assert(value != NULL);
    assert(strcmp(value, "ready") == 0);
    free(value);

    /* Owner decision 2026-12-10: kg_add triples enter as PROPOSED
     * candidates, not accepted evidence — the live programmatic
     * triple API follows the same rule as every legacy import. */
    Assertion added_out[4];
    assert(kg_assert_query_all("agent", "status", NULL, ASSERT_PROPOSED,
                               added_out, 4) == 1);
    assert(added_out[0].status == ASSERT_PROPOSED);
    assert(kg_assert_query_all("agent", "status", NULL, ASSERT_ACCEPTED,
                               added_out, 4) == 0);

    assert(kg_query("missing", NULL, NULL) == NULL);
    assert(kg_query(NULL, NULL, NULL) == NULL);
    assert(kg_add(NULL, "status", "invalid") != 0);

    for (int i = 0; i < 2000; ++i) {
        assert(kg_add("node", "index", "present") == 0);
    }
    value = kg_query("node", "index", "present");
    assert(value != NULL);
    free(value);

    char state_path[] = "/tmp/agi-kg-test-XXXXXX";
    int state_fd = mkstemp(state_path);
    assert(state_fd >= 0);
    assert(close(state_fd) == 0);
    assert(kg_save(state_path) == 0);

    kg_cleanup();
    kg_cleanup();
    assert(kg_load(state_path) == 1);
    value = kg_query("agent", "status", NULL);
    assert(value != NULL && strcmp(value, "ready") == 0);
    free(value);
    value = kg_query("agent\twith-tab", "line\nfeed", NULL);
    assert(value != NULL && strcmp(value, "back\\slash\rreturn") == 0);
    free(value);

    char legacy_path[] = "/tmp/agi-kg-legacy-XXXXXX";
    int legacy_fd = mkstemp(legacy_path);
    assert(legacy_fd >= 0);
    FILE *legacy = fdopen(legacy_fd, "w");
    assert(legacy != NULL);
    assert(fputs("legacy\tformat\treadable\n", legacy) >= 0);
    assert(fclose(legacy) == 0);
    assert(kg_load(legacy_path) == 1);
    value = kg_query("legacy", "format", NULL);
    assert(value != NULL && strcmp(value, "readable") == 0);
    free(value);

    /* Owner decision 2026-12-10: v1-triple upgrades enter as PROPOSED,
     * and a PROPOSED upgrade must not leak into ACCEPTED-only retrieval. */
    Assertion legacy_out[4];
    assert(kg_assert_query_all("legacy", "format", NULL, ASSERT_PROPOSED,
                               legacy_out, 4) == 1);
    assert(legacy_out[0].status == ASSERT_PROPOSED);
    assert(kg_assert_query_all("legacy", "format", NULL, ASSERT_ACCEPTED,
                               legacy_out, 4) == 0);

    /* PROPOSED survives save/reload: the v2 file persists the status
     * explicitly, and the v2 loader preserves it. */
    char legacy_v2_path[] = "/tmp/agi-kg-legacy-v2-XXXXXX";
    int legacy_v2_fd = mkstemp(legacy_v2_path);
    assert(legacy_v2_fd >= 0);
    assert(close(legacy_v2_fd) == 0);
    assert(kg_save(legacy_v2_path) == 0);
    kg_cleanup();
    assert(kg_load(legacy_v2_path) == 1);
    assert(kg_assert_query_all("legacy", "format", NULL, ASSERT_PROPOSED,
                               legacy_out, 4) == 1);
    assert(kg_assert_query_all("legacy", "format", NULL, ASSERT_ACCEPTED,
                               legacy_out, 4) == 0);
    assert(unlink(legacy_v2_path) == 0);

    char malformed_path[] = "/tmp/agi-kg-bad-XXXXXX";
    int malformed_fd = mkstemp(malformed_path);
    assert(malformed_fd >= 0);
    FILE *malformed = fdopen(malformed_fd, "w");
    assert(malformed != NULL);
    assert(fputs("new\tpredicate\tvalue\nmalformed\n", malformed) >= 0);
    assert(fclose(malformed) == 0);
    assert(kg_load(malformed_path) == -1);
    assert(kg_query("new", NULL, NULL) == NULL);

    assert(kg_load("/tmp/agi-kg-file-that-does-not-exist-987654") == 0);
    assert(unlink(malformed_path) == 0);
    assert(unlink(legacy_path) == 0);

    kg_cleanup();
    assert(unlink(state_path) == 0);

    /* --- Milestone C extension: kg_assert_query_all, retract/supersede,
     * v2 header handling (design §11.2). --- */
    assert(kg_init() == 0);

    Assertion mk_a;
    memset(&mk_a, 0, sizeof(mk_a));
    strcpy(mk_a.subject, "oak");
    strcpy(mk_a.predicate, "is_a");
    strcpy(mk_a.object, "tree");
    mk_a.category = ASSERT_FORMAL;
    mk_a.source_type = SRC_SYSTEM_SEED;
    strcpy(mk_a.source_id, "test");
    strcpy(mk_a.method, "test");
    mk_a.episode_id = -1;
    mk_a.confidence = 0.95f;
    mk_a.status = ASSERT_ACCEPTED;
    mk_a.supersedes_id = -1;
    mk_a.retracts_id = -1;
    int64_t oak_tree = kg_assert_add(&mk_a);
    assert(oak_tree > 0);

    strcpy(mk_a.subject, "oak");
    strcpy(mk_a.predicate, "property");
    strcpy(mk_a.object, "deciduous");
    mk_a.category = ASSERT_EMPIRICAL;
    mk_a.confidence = 0.9f;
    int64_t oak_prop = kg_assert_add(&mk_a);
    assert(oak_prop > oak_tree);

    strcpy(mk_a.subject, "birch");
    strcpy(mk_a.predicate, "is_a");
    strcpy(mk_a.object, "tree");
    mk_a.category = ASSERT_FORMAL;
    mk_a.confidence = 0.9f;
    int64_t birch_tree = kg_assert_add(&mk_a);
    assert(birch_tree > oak_prop);

    /* Multi-result query in insertion order, with wildcards. */
    Assertion qout[8];
    assert(kg_assert_query_all("oak", NULL, NULL, -1, qout, 8) == 2);
    assert(qout[0].id == (uint64_t)oak_tree);
    assert(qout[1].id == (uint64_t)oak_prop);
    assert(kg_assert_query_all(NULL, "is_a", "tree", -1, qout, 8) == 2);
    assert(qout[0].id == (uint64_t)oak_tree);
    assert(qout[1].id == (uint64_t)birch_tree);

    /* Functional conflict: a second is_a for oak disputes both. */
    strcpy(mk_a.subject, "oak");
    strcpy(mk_a.predicate, "is_a");
    strcpy(mk_a.object, "shrub");
    mk_a.confidence = 0.6f;
    int64_t oak_shrub = kg_assert_add(&mk_a);
    assert(oak_shrub > 0);
    assert(kg_dispute_count() == 1);
    Assertion qgot;
    assert(kg_assert_get((uint64_t)oak_tree, &qgot) == 0);
    assert(qgot.status == ASSERT_DISPUTED);
    assert(kg_assert_get((uint64_t)oak_shrub, &qgot) == 0);
    assert(qgot.status == ASSERT_DISPUTED);

    /* Retract: excluded by default, visible with the retracted filter,
     * reason recorded, history preserved. */
    assert(kg_assert_retract((uint64_t)oak_prop, "wrong property") == 0);
    assert(kg_assert_get((uint64_t)oak_prop, &qgot) == 0);
    assert(qgot.status == ASSERT_RETRACTED);
    assert(strcmp(qgot.retraction_reason, "wrong property") == 0);
    assert(strcmp(qgot.object, "deciduous") == 0);
    assert(kg_assert_query_all("oak", "property", NULL, -1, qout, 8) == 0);
    assert(kg_assert_query_all("oak", "property", NULL, ASSERT_RETRACTED,
                               qout, 8) == 1);
    assert(qout[0].id == (uint64_t)oak_prop);

    /* Supersede: the link is set both ways. */
    strcpy(mk_a.subject, "birch");
    strcpy(mk_a.predicate, "is_a");
    strcpy(mk_a.object, "tree");
    mk_a.confidence = 0.97f;
    int64_t birch_new = kg_assert_add(&mk_a);
    assert(birch_new > 0);
    assert(kg_assert_supersede((uint64_t)birch_tree, (uint64_t)birch_new) == 0);
    assert(kg_assert_get((uint64_t)birch_tree, &qgot) == 0);
    assert(qgot.status == ASSERT_RETRACTED);
    assert(qgot.supersedes_id == birch_new);
    assert(strcmp(qgot.retraction_reason, "superseded") == 0);
    assert(kg_assert_get((uint64_t)birch_new, &qgot) == 0);
    assert(qgot.supersedes_id == birch_tree);
    /* Truth hardening: the runtime-added replacement entered PROPOSED
     * even though mk_a.status said ACCEPTED. */
    assert(qgot.status == ASSERT_PROPOSED);

    /* v2 header handling: save writes "# AGI-KG 2", reload is identical. */
    char v2_path[] = "/tmp/agi-kg-v2-check-XXXXXX";
    int v2_fd = mkstemp(v2_path);
    assert(v2_fd >= 0);
    assert(close(v2_fd) == 0);
    assert(kg_save(v2_path) == 0);
    FILE *v2f = fopen(v2_path, "r");
    assert(v2f != NULL);
    char v2_header[32];
    assert(fgets(v2_header, sizeof(v2_header), v2f) != NULL);
    assert(strcmp(v2_header, "# AGI-KG 2\n") == 0);
    assert(fclose(v2f) == 0);
    kg_cleanup();
    assert(kg_load(v2_path) == 1);
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, qout, 8) == 3);
    assert(kg_assert_get((uint64_t)birch_new, &qgot) == 0);
    assert(qgot.confidence == 0.97f);
    assert(qgot.supersedes_id == birch_tree);
    assert(kg_dispute_count() == 1);
    assert(unlink(v2_path) == 0);
    kg_cleanup();

    assert(kg_init() == 0);
    kg_cleanup();
    return 0;
}
