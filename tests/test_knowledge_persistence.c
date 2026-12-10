/* tests/test_knowledge_persistence.c — Milestone C persistence (§11.1).
 *
 * Covers: KG save -> fresh load -> query round-trip 1.0 (ids/confidences/
 * statuses identical); v1->v2 migration persistence (load v1, save, reload
 * as v2, identical); web strict load (valid v1, valid v2, malformed lines
 * counted + reported, out-of-range edge type rejected, truncated file
 * handled); atomic-save behavior (a failed save leaves the last valid
 * snapshot intact; a failed load rolls back).
 *
 * The semantic web has no reset API (semantic_web_init loads once per
 * process), so each web-load scenario runs in a FRESH CHILD PROCESS: the
 * parent writes the fixture file into a temp dir, then re-execs this
 * binary with a "webload"/"webcheck" mode that chdirs there, loads, and
 * asserts. The parent asserts the child exits 0.
 *
 * NOT tested here (Stage D did not land): reload merge, ltm_reload,
 * warning_mask — see the Stage F summary.
 *
 * A truncated web file is NOT a whole-load failure: the loader counts the
 * cut line as skipped and reports it (status 1) while keeping the intact
 * nodes. That is the implemented strict-load contract, and it is what is
 * asserted here — the truncated node is rejected, never silently loaded.
 */
#include "knowledge_graph.h"
#include "semantic_web.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static char tmpdir[256];

static void write_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    assert(f != NULL);
    assert(fputs(content, f) >= 0);
    assert(fclose(f) == 0);
}

static Assertion mk(const char *s, const char *p, const char *o,
                    AssertionCategory cat, AssertionSourceType src,
                    float conf) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = cat;
    a.source_type = src;
    strcpy(a.source_id, "persistence-fixture");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = conf;
    a.status = ASSERT_ACCEPTED;
    a.supersedes_id = -1;
    a.retracts_id = -1;
    a.premise_count = 0;
    return a;
}

static int64_t add(Assertion a) {
    int64_t id = kg_assert_add(&a);
    assert(id > 0);
    return id;
}

/* --- child modes (fresh process per web-load scenario) ---------------- */

static int child_webload(const char *dir, int exp_loaded, int exp_skipped,
                         int exp_first_bad, int exp_status,
                         int exp_reverse) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    semantic_web_load_report rep = semantic_web_load_status();
    printf("[webload] %s: loaded=%d skipped=%d first_bad=%d status=%d "
           "reverse_causal=%d\n",
           dir, rep.loaded_nodes, rep.skipped_lines, rep.first_bad_line,
           rep.status, rep.reverse_causal_edges);
    assert(rep.loaded_nodes == exp_loaded);
    assert(rep.skipped_lines == exp_skipped);
    assert(rep.first_bad_line == exp_first_bad);
    assert(rep.status == exp_status);
    assert(rep.reverse_causal_edges == exp_reverse);
    return 0;
}

static int child_webcheck(const char *dir, const char *scenario) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    semantic_web_load_report rep = semantic_web_load_status();
    assert(rep.status == 0);
    if (strcmp(scenario, "v1") == 0) {
        assert(semantic_web_node_count() == 2);
        const web_node *alpha = semantic_web_node(0);
        const web_node *beta = semantic_web_node(1);
        assert(strcmp(alpha->word, "alpha") == 0);
        assert(strcmp(alpha->definition, "first letter") == 0);
        assert(alpha->edge_count == 1);
        assert(alpha->edges[0].target == 1);
        assert(alpha->edges[0].type == link_related);
        assert(alpha->edges[0].strength == 0.5f);
        assert(alpha->edges[0].observed == 2);
        assert(alpha->edges[0].derived == 0); /* v1: learned by default */
        assert(strcmp(alpha->edges[0].method, "learned") == 0);
        assert(strcmp(beta->word, "beta") == 0);
    } else if (strcmp(scenario, "v2") == 0) {
        assert(semantic_web_node_count() == 2);
        const web_node *gamma = semantic_web_node(0);
        const web_node *delta = semantic_web_node(1);
        assert(strcmp(gamma->word, "gamma") == 0);
        assert(strcmp(gamma->definition, "a word") == 0);
        assert(strcmp(gamma->example, "") == 0); /* empty field parses */
        assert(gamma->edge_count == 1);
        assert(gamma->edges[0].target == 1);
        assert(gamma->edges[0].type == link_causes);
        assert(gamma->edges[0].strength == 0.7f);
        assert(gamma->edges[0].observed == 3);
        assert(gamma->edges[0].derived == 1);
        assert(strcmp(gamma->edges[0].method, "transitive-closure") == 0);
        assert(strcmp(delta->word, "delta") == 0);
        assert(strcmp(delta->definition, "") == 0);
        assert(strcmp(delta->example, "an example") == 0);
    } else {
        assert(0 && "unknown webcheck scenario");
    }
    return 0;
}

/* Fork + exec this binary in a child mode; assert it exits 0. */
static void run_child(char *const argv[]) {
    pid_t pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        execv("/proc/self/exe", argv);
        _exit(127); /* exec failed */
    }
    int status = 0;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

static char *num_arg(char *buf, size_t n, int v) {
    snprintf(buf, n, "%d", v);
    return buf;
}

/* --- KG round-trip ------------------------------------------------------ */

static void test_kg_round_trip(void) {
    assert(kg_init() == 0);

    int64_t id1 = add(mk("oak", "is_a", "tree", ASSERT_FORMAL,
                         SRC_SYSTEM_SEED, 0.95f));
    Assertion d = mk("oak", "causes", "shade", ASSERT_INTERPRETIVE,
                     SRC_INFERENCE, 0.42f);
    strcpy(d.method, "transitive-closure");
    strcpy(d.derivation_method, "transitive-closure");
    d.premise_ids[0] = (uint64_t)id1;
    d.premise_count = 1;
    int64_t id2 = add(d);
    int64_t id3 = add(mk("water", "is_a", "liquid", ASSERT_FORMAL,
                         SRC_SYSTEM_SEED, 0.95f));
    int64_t id4 = add(mk("water", "is_a", "solid", ASSERT_FORMAL,
                         SRC_TEXT_PARSE, 0.6f)); /* disputed pair with id3 */
    assert(kg_dispute_count() == 1);
    int64_t id5 = add(mk("elm", "is_a", "tree", ASSERT_FORMAL,
                         SRC_SYSTEM_SEED, 0.8f));
    assert(kg_assert_retract((uint64_t)id5, "misidentified") == 0);
    /* Superseded pair: old retracted, new carries the link. */
    int64_t id6 = add(mk("iron", "property", "magnetic", ASSERT_EMPIRICAL,
                         SRC_SENSOR, 0.7f));
    int64_t id7 = add(mk("iron", "property", "magnetic", ASSERT_EMPIRICAL,
                         SRC_SENSOR, 0.95f));
    assert(kg_assert_supersede((uint64_t)id6, (uint64_t)id7) == 0);
    int64_t id8 = add(mk("fire", "causes", "smoke", ASSERT_INTERPRETIVE,
                         SRC_TEXT_PARSE, 0.9f));
    (void)id8;

    /* Snapshot the expected state before saving. */
    Assertion all_before[16];
    int n_all = kg_assert_query_all(NULL, NULL, NULL, -1, all_before, 16);
    Assertion ret_before[16];
    int n_ret = kg_assert_query_all(NULL, NULL, NULL, ASSERT_RETRACTED,
                                    ret_before, 16);
    assert(n_all == 6 && n_ret == 2); /* id5 + id6 retracted */

    char path[300];
    snprintf(path, sizeof(path), "%s/kg-roundtrip.dat", tmpdir);
    assert(kg_save(path) == 0);

    kg_cleanup();
    assert(kg_load(path) == 1);

    Assertion all_after[16];
    int n_all2 = kg_assert_query_all(NULL, NULL, NULL, -1, all_after, 16);
    Assertion ret_after[16];
    int n_ret2 = kg_assert_query_all(NULL, NULL, NULL, ASSERT_RETRACTED,
                                     ret_after, 16);
    assert(n_all2 == n_all && n_ret2 == n_ret);
    int identical = 0, compared = 0;
    for (int i = 0; i < n_all; i++) {
        Assertion got;
        assert(kg_assert_get(all_before[i].id, &got) == 0);
        compared++;
        if (got.id == all_before[i].id &&
            strcmp(got.subject, all_before[i].subject) == 0 &&
            strcmp(got.predicate, all_before[i].predicate) == 0 &&
            strcmp(got.object, all_before[i].object) == 0 &&
            got.confidence == all_before[i].confidence &&
            got.status == all_before[i].status &&
            got.category == all_before[i].category &&
            got.source_type == all_before[i].source_type &&
            got.premise_count == all_before[i].premise_count &&
            strcmp(got.derivation_method,
                   all_before[i].derivation_method) == 0 &&
            strcmp(got.retraction_reason,
                   all_before[i].retraction_reason) == 0 &&
            got.supersedes_id == all_before[i].supersedes_id)
            identical++;
    }
    for (int i = 0; i < n_ret; i++) {
        Assertion got;
        assert(kg_assert_get(ret_before[i].id, &got) == 0);
        compared++;
        if (got.status == ASSERT_RETRACTED &&
            strcmp(got.retraction_reason,
                   ret_before[i].retraction_reason) == 0)
            identical++;
    }
    double round_trip = (double)identical / (double)compared;
    printf("[persistence] KG round-trip: %d/%d identical = %.3f "
           "(gate 1.0)\n",
           identical, compared, round_trip);
    assert(round_trip == 1.0);
    assert(kg_dispute_count() == 1);

    /* Spot-check the interesting records after reload. */
    Assertion got;
    assert(kg_assert_get((uint64_t)id2, &got) == 0);
    assert(got.premise_count == 1);
    assert(got.premise_ids[0] == (uint64_t)id1);
    assert(strcmp(got.derivation_method, "transitive-closure") == 0);
    assert(kg_assert_get((uint64_t)id4, &got) == 0);
    assert(got.status == ASSERT_DISPUTED);
    assert(kg_assert_get((uint64_t)id5, &got) == 0);
    assert(strcmp(got.retraction_reason, "misidentified") == 0);
    assert(kg_assert_get((uint64_t)id6, &got) == 0);
    assert(got.supersedes_id == id7);
    assert(kg_assert_get((uint64_t)id7, &got) == 0);
    assert(got.supersedes_id == id6);
    (void)id3;
    kg_cleanup();
}

static void test_v1_to_v2_migration_persistence(void) {
    char v1path[300], v2path[300];
    snprintf(v1path, sizeof(v1path), "%s/kg-mig-v1.dat", tmpdir);
    snprintf(v2path, sizeof(v2path), "%s/kg-mig-v2.dat", tmpdir);
    write_file(v1path,
               "# AGI-KG 1\n"
               "legacy\tsubject\tvalue\n"
               "fire\tcauses\tsmoke\n"
               "water\tis_a\tliquid\n");
    assert(kg_init() == 0);
    assert(kg_load(v1path) == 1);
    Assertion first[4];
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, first, 4) == 3);
    uint64_t ids[3];
    for (int i = 0; i < 3; i++) ids[i] = first[i].id;

    /* Save: the next write is v2. Reload as v2: identical ids + triples. */
    assert(kg_save(v2path) == 0);
    FILE *f = fopen(v2path, "r");
    assert(f != NULL);
    char header[64];
    assert(fgets(header, sizeof(header), f) != NULL);
    assert(strcmp(header, "# AGI-KG 2\n") == 0);
    assert(fclose(f) == 0);

    kg_cleanup();
    assert(kg_load(v2path) == 1);
    Assertion after[4];
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, after, 4) == 3);
    for (int i = 0; i < 3; i++) {
        assert(after[i].id == ids[i]);
        assert(after[i].source_type == SRC_LEGACY);
        assert(after[i].confidence == 0.5f);
        /* Owner decision 2026-12-10: all legacy imports enter as
         * PROPOSED, including v1-triple upgrades. The v2 save persists
         * PROPOSED explicitly and the v2 loader preserves it, so the
         * migrated facts stay PROPOSED after save+reload. */
        assert(after[i].status == ASSERT_PROPOSED);
    }
    assert(strcmp(after[0].subject, "legacy") == 0);
    assert(strcmp(after[1].subject, "fire") == 0);
    assert(strcmp(after[2].subject, "water") == 0);
    printf("[persistence] v1->v2 migration: 3/3 identical after "
           "save+reload as v2\n");

    /* Empty file loads as an empty store (valid input, zero assertions). */
    char emptypath[300];
    snprintf(emptypath, sizeof(emptypath), "%s/kg-empty.dat", tmpdir);
    write_file(emptypath, "");
    kg_cleanup();
    assert(kg_load(emptypath) == 1);
    assert(kg_assert_query_all(NULL, NULL, NULL, -1, after, 4) == 0);
    kg_cleanup();
}

static void test_failed_save_and_load(void) {
    char goodpath[300], badpath[300];
    snprintf(goodpath, sizeof(goodpath), "%s/kg-good.dat", tmpdir);
    snprintf(badpath, sizeof(badpath), "%s/kg-bad.dat", tmpdir);

    assert(kg_init() == 0);
    int64_t id = add(mk("keep", "is_a", "fact", ASSERT_FORMAL,
                        SRC_SYSTEM_SEED, 0.9f));
    assert(kg_save(goodpath) == 0);

    /* A failed save (target is a directory) leaves the good snapshot
     * intact: it still loads identically afterwards. */
    assert(kg_save(tmpdir) == -1);
    kg_cleanup();
    assert(kg_load(goodpath) == 1);
    Assertion got;
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    assert(strcmp(got.subject, "keep") == 0);

    /* A failed load rolls back: in-memory state is untouched, and the
     * good snapshot still loads after the failure. */
    write_file(badpath, "# AGI-KG 2\n1\tonly\ttwo\n");
    assert(kg_load(badpath) == -1);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    kg_cleanup();
    assert(kg_load(goodpath) == 1);
    assert(kg_assert_get((uint64_t)id, &got) == 0);
    printf("[persistence] failed save (directory target) + failed load "
           "(malformed): last valid snapshot survives, load rolls back\n");
    kg_cleanup();
}

static void test_web_strict_load(void) {
    char dir[300], path[320];
    char n0[16], n1[16], n2[16], n3[16], n4[16];

    /* Valid v1 (old header, 4 edge columns, no escaping). */
    snprintf(dir, sizeof(dir), "%s/web-v1", tmpdir);
    assert(mkdir(dir, 0700) == 0);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    write_file(path,
               "# Semantic Web Knowledge Base\n"
               "# Format: word|definition|example|familiarity|last_seen|"
               "edge_count|(target|type|strength|observed)*\n"
               "alpha|first letter|example a|0.500|1700000000|1|1|3|0.500|2\n"
               "beta|second letter|example b|0.300|1700000000|0\n");
    {
        char *argv[] = {"test_knowledge_persistence", "webload", dir,
                        num_arg(n0, sizeof(n0), 2),  /* loaded */
                        num_arg(n1, sizeof(n1), 0),  /* skipped */
                        num_arg(n2, sizeof(n2), 0),  /* first_bad */
                        num_arg(n3, sizeof(n3), 0),  /* status */
                        num_arg(n4, sizeof(n4), 0),  /* reverse */
                        NULL};
        run_child(argv);
        char *argv2[] = {"test_knowledge_persistence", "webcheck", dir,
                         "v1", NULL};
        run_child(argv2);
    }

    /* Valid v2 (derived/method columns, empty fields). */
    snprintf(dir, sizeof(dir), "%s/web-v2", tmpdir);
    assert(mkdir(dir, 0700) == 0);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    write_file(path,
               "# AGI-WEB 2\n"
               "# Format: word|definition|example|familiarity|last_seen|"
               "edge_count|(target|type|strength|observed|derived|method)*\n"
               "gamma|a word||0.800|1700000000|1|1|4|0.700|3|1|"
               "transitive-closure\n"
               "delta||an example|0.200|1700000000|0\n");
    {
        char *argv[] = {"test_knowledge_persistence", "webload", dir,
                        num_arg(n0, sizeof(n0), 2),
                        num_arg(n1, sizeof(n1), 0),
                        num_arg(n2, sizeof(n2), 0),
                        num_arg(n3, sizeof(n3), 0),
                        num_arg(n4, sizeof(n4), 0), NULL};
        run_child(argv);
        char *argv2[] = {"test_knowledge_persistence", "webcheck", dir,
                         "v2", NULL};
        run_child(argv2);
    }

    /* Malformed lines counted + reported (out-of-range type, strength
     * > 1, short field count); good lines still load. */
    snprintf(dir, sizeof(dir), "%s/web-bad", tmpdir);
    assert(mkdir(dir, 0700) == 0);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    write_file(path,
               "# AGI-WEB 2\n"
               "# Format: word|definition|example|familiarity|last_seen|"
               "edge_count|(target|type|strength|observed|derived|method)*\n"
               "good|ok||0.500|1700000000|0\n"
               "badtype|ok||0.500|1700000000|1|0|99|0.500|1|0|learned\n"
               "badstrength|ok||0.500|1700000000|1|0|3|1.500|1|0|learned\n"
               "short|ok\n"
               "good2|ok||0.500|1700000000|0\n");
    {
        /* Physical lines: 1 header, 2 comment, 3 good, 4 badtype,
         * 5 badstrength, 6 short, 7 good2. */
        char *argv[] = {"test_knowledge_persistence", "webload", dir,
                        num_arg(n0, sizeof(n0), 2),
                        num_arg(n1, sizeof(n1), 3),
                        num_arg(n2, sizeof(n2), 4),
                        num_arg(n3, sizeof(n3), 1),
                        num_arg(n4, sizeof(n4), 0), NULL};
        run_child(argv);
    }

    /* Truncated file: the cut line is skipped + reported, the intact
     * node loads; nothing is silently accepted. */
    snprintf(dir, sizeof(dir), "%s/web-trunc", tmpdir);
    assert(mkdir(dir, 0700) == 0);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    write_file(path,
               "# AGI-WEB 2\n"
               "# Format: word|definition|example|familiarity|last_seen|"
               "edge_count|(target|type|strength|observed|derived|method)*\n"
               "gamma|a word||0.800|1700000000|1|1|4|0.700|3|1|"
               "transitive-closure\n"
               "delta||an exa");
    {
        char *argv[] = {"test_knowledge_persistence", "webload", dir,
                        num_arg(n0, sizeof(n0), 1),
                        num_arg(n1, sizeof(n1), 1),
                        num_arg(n2, sizeof(n2), 4),
                        num_arg(n3, sizeof(n3), 1),
                        num_arg(n4, sizeof(n4), 0), NULL};
        run_child(argv);
    }

    /* Reverse-causal edges are reported, not rewritten or dropped. */
    snprintf(dir, sizeof(dir), "%s/web-rev", tmpdir);
    assert(mkdir(dir, 0700) == 0);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    write_file(path,
               "# AGI-WEB 2\n"
               "# Format: word|definition|example|familiarity|last_seen|"
               "edge_count|(target|type|strength|observed|derived|method)*\n"
               "a|||0.500|1700000000|1|1|4|0.500|1|0|learned\n"
               "b|||0.500|1700000000|1|0|4|0.500|1|0|learned\n");
    {
        char *argv[] = {"test_knowledge_persistence", "webload", dir,
                        num_arg(n0, sizeof(n0), 2),
                        num_arg(n1, sizeof(n1), 0),
                        num_arg(n2, sizeof(n2), 0),
                        num_arg(n3, sizeof(n3), 0),
                        num_arg(n4, sizeof(n4), 2), NULL};
        run_child(argv);
    }

    printf("[persistence] web strict load: valid v1/v2, malformed counted "
           "(3 skipped, first bad line 4), out-of-range type rejected, "
           "truncated line skipped, reverse-causal reported (2)\n");
}

int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "webload") == 0) {
        assert(argc == 8); /* prog, "webload", dir, 5 report numbers */
        return child_webload(argv[2], atoi(argv[3]), atoi(argv[4]),
                             atoi(argv[5]), atoi(argv[6]), atoi(argv[7]));
    }
    if (argc >= 2 && strcmp(argv[1], "webcheck") == 0) {
        assert(argc == 4);
        return child_webcheck(argv[2], argv[3]);
    }

    char tmpl[] = "/tmp/agi-kg-persist-XXXXXX";
    assert(mkdtemp(tmpl) != NULL);
    strcpy(tmpdir, tmpl);

    test_kg_round_trip();
    test_v1_to_v2_migration_persistence();
    test_failed_save_and_load();
    test_web_strict_load();

    char cmd[320];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", tmpdir);
    assert(system(cmd) == 0);
    printf("test_knowledge_persistence: PASS\n");
    return 0;
}
