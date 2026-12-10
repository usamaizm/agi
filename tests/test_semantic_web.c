/* tests/test_semantic_web.c — semantic web v2 + unlink + evolve (Milestone C,
 * design §3.4, §11.2).
 *
 * Covers: strict load (valid v1/v2), escaping round-trip with | and \ in
 * fields, newline rejection on save (previous file intact), unlink (removes
 * the edge, keeps others, double-unlink -1), evolve decay bounds
 * (familiarity floor 0.05), link_by_name one-direction for causes/is_a and
 * bidirectional for related, plus the Stage C ecc audit/conflict classes
 * and exact-duplicate-only consistency (no other test covers ecc).
 *
 * The web has no reset API (semantic_web_init loads once per process), so
 * each load scenario runs in a FRESH CHILD PROCESS: the parent writes the
 * fixture file into a temp dir, then re-execs this binary with a mode that
 * chdirs there, loads, and asserts. The parent asserts the child exits 0.
 * The live-web tests (link_by_name / unlink) run in the parent process
 * after chdir into its own temp dir, so semantic_web.dat never touches
 * the repo checkout.
 */
#include "ecc.h"
#include "semantic_web.h"

#include <assert.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static char tmpdir[256];

static void write_file(const char *path, const char *content) {
    FILE *f = fopen(path, "w");
    assert(f != NULL);
    assert(fputs(content, f) >= 0);
    assert(fclose(f) == 0);
}

static int file_exists(const char *path) {
    return access(path, F_OK) == 0;
}

/* --- child modes (fresh process per scenario) -------------------------- */

static int child_webload(const char *dir, int exp_loaded, int exp_skipped,
                         int exp_first_bad, int exp_status,
                         int exp_reverse) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    semantic_web_load_report rep = semantic_web_load_status();
    printf("[webload] %s: loaded=%d skipped=%d first_bad=%d status=%d "
           "reverse=%d\n",
           dir, rep.loaded_nodes, rep.skipped_lines, rep.first_bad_line,
           rep.status, rep.reverse_causal_edges);
    assert(rep.loaded_nodes == exp_loaded);
    assert(rep.skipped_lines == exp_skipped);
    assert(rep.first_bad_line == exp_first_bad);
    assert(rep.status == exp_status);
    assert(rep.reverse_causal_edges == exp_reverse);
    return 0;
}

static int child_roundtrip(const char *dir) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    assert(semantic_web_load_status().status == 0);
    assert(semantic_web_node_count() == 2);
    int wi = semantic_web_find("pipe|word");
    int oi = semantic_web_find("other");
    assert(wi >= 0 && oi >= 0);
    const web_node *w = semantic_web_node(wi);
    assert(strcmp(w->word, "pipe|word") == 0);
    assert(strcmp(w->definition, "def with | pipe and \\ backslash") == 0);
    assert(strcmp(w->example, "ex|ample") == 0);
    assert(w->edge_count == 1);
    assert(w->edges[0].target == oi);
    assert(w->edges[0].type == link_related);
    assert(w->edges[0].strength == 0.7f);
    assert(w->edges[0].derived == 1);
    assert(strcmp(w->edges[0].method, "transitive-closure") == 0);
    assert(semantic_web_node(oi)->edge_count == 0);
    printf("[web] escaping round-trip: '|' and '\\' survive save+load, "
           "derived edge kept\n");
    return 0;
}

static int child_keepgood(const char *dir) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    assert(semantic_web_load_status().status == 0);
    int ki = semantic_web_find("keep");
    assert(ki >= 0);
    /* The failed save (newline in the definition) must not have touched
     * the previous good snapshot. */
    assert(strcmp(semantic_web_node(ki)->definition, "good definition") ==
           0);
    printf("[web] newline-rejected save left the previous file intact\n");
    return 0;
}

static int child_savenewline(const char *dir) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    int ki = semantic_web_add_word("keep");
    assert(ki >= 0);
    semantic_web_add_definition(ki, "good definition");
    assert(file_exists("semantic_web.dat"));
    /* A newline in a field is rejected on write: the save fails. */
    semantic_web_add_definition(ki, "bad\ndefinition");
    assert(semantic_web_save() != AGI_OK);
    printf("[web] save with newline in a field rejected (AGI_ERR_IO)\n");
    return 0;
}

static int child_evolve(const char *dir) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    assert(semantic_web_load_status().status == 0);
    int oldi = semantic_web_find("old");
    int olderi = semantic_web_find("older");
    int freshi = semantic_web_find("fresh");
    assert(oldi >= 0 && olderi >= 0 && freshi >= 0);
    assert(semantic_web_familiarity(oldi) == 0.04f);
    assert(semantic_web_familiarity(olderi) == 0.5f);
    assert(semantic_web_familiarity(freshi) == 0.5f);
    const web_node *old = semantic_web_node(oldi);
    assert(old->edge_count == 2);
    assert(old->edges[0].observed == 6);
    assert(old->edges[0].strength == 0.5f);
    assert(old->edges[1].observed == 3);

    semantic_web_evolve();
    /* 40 days unseen: decay applies. 0.04 * 0.95 = 0.038 -> floor 0.05. */
    assert(semantic_web_familiarity(oldi) == 0.05f);
    /* 0.5 * 0.95 = 0.475, above the floor. */
    assert(fabsf(semantic_web_familiarity(olderi) - 0.475f) < 0.0001f);
    /* Seen recently: no decay. */
    assert(semantic_web_familiarity(freshi) == 0.5f);
    /* observed > 5 strengthens +0.02; observed <= 5 is unchanged. */
    old = semantic_web_node(oldi);
    assert(fabsf(old->edges[0].strength - 0.52f) < 0.0001f);
    assert(old->edges[1].strength == 0.5f);

    /* Repeated evolution never drops familiarity below the floor. */
    semantic_web_evolve();
    semantic_web_evolve();
    assert(semantic_web_familiarity(oldi) == 0.05f);
    assert(semantic_web_familiarity(olderi) >= 0.05f);
    printf("[web] evolve: decay x0.95 after 30d, floor 0.05, "
           "observed>5 strengthens +0.02\n");
    return 0;
}

static int child_ecc(const char *dir) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    assert(semantic_web_load_status().status == 0);
    assert(semantic_web_node_count() == 4);

    /* Audit: the is_a+related pair to one target and the
     * synonym+antonym co-presence are both severity_error conflicts. */
    web_issue issues[16];
    int n = ecc_audit_web(issues, 16);
    int errors = 0;
    for (int i = 0; i < n; i++)
        if (issues[i].severity == severity_error) errors++;
    assert(errors == 2);
    printf("[web] ecc audit: %d issues, %d severity_error conflicts\n", n,
           errors);

    /* Consistency removes exactly the one exact duplicate (same target,
     * type AND derived flag). The legitimate is_a+related pair and the
     * learned+derived same-type pair both survive. */
    int fixed = ecc_check_consistency();
    assert(fixed == 1);
    int wi = semantic_web_find("w");
    int ti = semantic_web_find("t");
    assert(wi >= 0 && ti >= 0);
    const web_node *w = semantic_web_node(wi);
    assert(w->edge_count == 4);
    int has_is_a = 0, has_related = 0;
    for (int e = 0; e < w->edge_count; e++) {
        if (w->edges[e].target == ti && w->edges[e].type == link_is_a)
            has_is_a = 1;
        if (w->edges[e].target == ti && w->edges[e].type == link_related)
            has_related = 1;
    }
    assert(has_is_a && has_related);
    const web_node *t = semantic_web_node(ti);
    assert(t->edge_count == 2); /* learned + derived related both kept */
    printf("[web] ecc consistency: 1 exact duplicate removed, "
           "different-type and learned+derived pairs kept\n");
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

static void make_dir(const char *dir) {
    assert(mkdir(dir, 0700) == 0);
}

/* --- parent: live-web tests -------------------------------------------- */

static void test_link_by_name_direction(void) {
    assert(semantic_web_init() == AGI_OK);
    assert(semantic_web_node_count() == 0);
    assert(semantic_web_load_status().status == 0);

    /* causes / is_a are asymmetric: one direction only. */
    semantic_web_link_by_name("fire", "smoke", link_causes);
    int fire = semantic_web_find("fire");
    int smoke = semantic_web_find("smoke");
    assert(fire >= 0 && smoke >= 0);
    assert(semantic_web_connection_strength(fire, smoke) > 0.0f);
    assert(semantic_web_connection_strength(smoke, fire) == 0.0f);

    semantic_web_link_by_name("dog", "mammal", link_is_a);
    int dog = semantic_web_find("dog");
    int mammal = semantic_web_find("mammal");
    assert(dog >= 0 && mammal >= 0);
    assert(semantic_web_connection_strength(dog, mammal) > 0.0f);
    assert(semantic_web_connection_strength(mammal, dog) == 0.0f);

    /* related / synonym are symmetric: both directions. */
    semantic_web_link_by_name("oak", "forest", link_related);
    int oak = semantic_web_find("oak");
    int forest = semantic_web_find("forest");
    assert(semantic_web_connection_strength(oak, forest) > 0.0f);
    assert(semantic_web_connection_strength(forest, oak) > 0.0f);

    semantic_web_link_by_name("big", "large", link_synonym);
    int big = semantic_web_find("big");
    int large = semantic_web_find("large");
    assert(semantic_web_connection_strength(big, large) > 0.0f);
    assert(semantic_web_connection_strength(large, big) > 0.0f);

    /* The reverse-causal report stays clean: no symmetric causes/is_a
     * edges were created. */
    assert(semantic_web_load_status().reverse_causal_edges == 0);
    printf("[web] link_by_name: causes/is_a one-direction, "
           "related/synonym bidirectional\n");
}

static void test_unlink(void) {
    semantic_web_link_by_name("hub", "a", link_related);
    semantic_web_link_by_name("hub", "b", link_related);
    int hub = semantic_web_find("hub");
    int a = semantic_web_find("a");
    int b = semantic_web_find("b");
    assert(hub >= 0 && a >= 0 && b >= 0);
    assert(semantic_web_connection_strength(hub, a) > 0.0f);
    assert(semantic_web_connection_strength(hub, b) > 0.0f);

    /* Removes the edge, keeps the other edge and all nodes. */
    assert(semantic_web_unlink("hub", "a", link_related) == 0);
    assert(semantic_web_connection_strength(hub, a) == 0.0f);
    assert(semantic_web_connection_strength(hub, b) > 0.0f);
    assert(semantic_web_find("hub") >= 0);
    assert(semantic_web_find("a") >= 0);
    /* The reverse edge (a -> hub, symmetric related) is untouched. */
    assert(semantic_web_connection_strength(a, hub) > 0.0f);

    /* Double-unlink, missing node, bad type, NULL input all fail. */
    assert(semantic_web_unlink("hub", "a", link_related) == -1);
    assert(semantic_web_unlink("hub", "missing", link_related) == -1);
    assert(semantic_web_unlink("missing", "a", link_related) == -1);
    assert(semantic_web_unlink("hub", "b", (link_type)99) == -1);
    assert(semantic_web_unlink(NULL, "b", link_related) == -1);
    assert(semantic_web_unlink("hub", NULL, link_related) == -1);
    assert(semantic_web_connection_strength(hub, b) > 0.0f);
    printf("[web] unlink: removes one edge, keeps others and all nodes; "
           "double/missing/bad-type unlink -1\n");
}

static void test_escaping_round_trip(void) {
    char dir[300];
    snprintf(dir, sizeof(dir), "%s/web-escape", tmpdir);
    make_dir(dir);
    /* Build the web in a child (fresh process, own cwd), then verify
     * the round-trip by loading it in another child. */
    {
        char *argv[] = {"test_semantic_web", "build-escape", dir, NULL};
        run_child(argv);
        char *argv2[] = {"test_semantic_web", "roundtrip", dir, NULL};
        run_child(argv2);
    }
}

static int child_build_escape(const char *dir) {
    assert(chdir(dir) == 0);
    assert(semantic_web_init() == AGI_OK);
    int wi = semantic_web_add_word("pipe|word");
    assert(wi >= 0);
    semantic_web_add_definition(wi, "def with | pipe and \\ backslash");
    semantic_web_add_example(wi, "ex|ample");
    int oi = semantic_web_add_word("other");
    assert(oi >= 0);
    assert(semantic_web_link_derived("pipe|word", "other", link_related,
                                     0.7f, "transitive-closure") == 0);
    assert(semantic_web_save() == AGI_OK);
    return 0;
}

static void test_strict_load_children(void) {
    char dir[300], path[320];
    char n0[16], n1[16], n2[16], n3[16], n4[16];

    /* Valid v1. */
    snprintf(dir, sizeof(dir), "%s/web-v1", tmpdir);
    make_dir(dir);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    write_file(path,
               "# Semantic Web Knowledge Base\n"
               "alpha|first letter|example a|0.500|1700000000|1|1|3|0.500|2\n"
               "beta|second letter|example b|0.300|1700000000|0\n");
    {
        char *argv[] = {"test_semantic_web", "webload", dir,
                        num_arg(n0, sizeof(n0), 2),
                        num_arg(n1, sizeof(n1), 0),
                        num_arg(n2, sizeof(n2), 0),
                        num_arg(n3, sizeof(n3), 0),
                        num_arg(n4, sizeof(n4), 0), NULL};
        run_child(argv);
    }

    /* Valid v2 with a derived edge. */
    snprintf(dir, sizeof(dir), "%s/web-v2", tmpdir);
    make_dir(dir);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    write_file(path,
               "# AGI-WEB 2\n"
               "# Format: word|definition|example|familiarity|last_seen|"
               "edge_count|(target|type|strength|observed|derived|method)*\n"
               "gamma|a word||0.800|1700000000|1|1|4|0.700|3|1|"
               "transitive-closure\n"
               "delta||an example|0.200|1700000000|0\n");
    {
        char *argv[] = {"test_semantic_web", "webload", dir,
                        num_arg(n0, sizeof(n0), 2),
                        num_arg(n1, sizeof(n1), 0),
                        num_arg(n2, sizeof(n2), 0),
                        num_arg(n3, sizeof(n3), 0),
                        num_arg(n4, sizeof(n4), 0), NULL};
        run_child(argv);
    }
    printf("[web] strict load: valid v1 and v2 both load clean\n");
}

static void test_newline_rejection(void) {
    char dir[300];
    snprintf(dir, sizeof(dir), "%s/web-newline", tmpdir);
    make_dir(dir);
    {
        char *argv[] = {"test_semantic_web", "savenewline", dir, NULL};
        run_child(argv);
        /* No temp file left behind by the failed save. */
        DIR *d = opendir(dir);
        assert(d != NULL);
        struct dirent *ent;
        int files = 0;
        while ((ent = readdir(d)) != NULL) {
            if (ent->d_name[0] == '.') continue;
            files++;
            assert(strcmp(ent->d_name, "semantic_web.dat") == 0);
        }
        assert(files == 1);
        assert(closedir(d) == 0);
        char *argv2[] = {"test_semantic_web", "keepgood", dir, NULL};
        run_child(argv2);
    }
}

static void test_evolve_child(void) {
    char dir[300], path[320];
    snprintf(dir, sizeof(dir), "%s/web-evolve", tmpdir);
    make_dir(dir);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    time_t now = time(NULL);
    char content[1024];
    /* old: 40 days unseen, familiarity 0.04 (floor case), one edge
     * observed 6 (strengthens) and one observed 3 (unchanged).
     * older: 40 days unseen, familiarity 0.5 (plain decay).
     * fresh: seen now, familiarity 0.5 (no decay). */
    snprintf(content, sizeof(content),
             "# AGI-WEB 2\n"
             "# Format: word|definition|example|familiarity|last_seen|"
             "edge_count|(target|type|strength|observed|derived|method)*\n"
             "old|||0.040|%lld|2|1|3|0.500|6|0|learned|"
             "2|3|0.500|3|0|learned\n"
             "older|||0.500|%lld|0\n"
             "fresh|||0.500|%lld|0\n",
             (long long)(now - 40 * 86400), (long long)(now - 40 * 86400),
             (long long)now);
    write_file(path, content);
    char *argv[] = {"test_semantic_web", "evolve", dir, NULL};
    run_child(argv);
}

static void test_ecc_child(void) {
    char dir[300], path[320];
    snprintf(dir, sizeof(dir), "%s/web-ecc", tmpdir);
    make_dir(dir);
    snprintf(path, sizeof(path), "%s/semantic_web.dat", dir);
    /* Nodes: 0 w, 1 t, 2 s, 3 a.
     * w: is_a->t, related->t (same target, different types), synonym->s
     * twice (exact duplicate), antonym->a (synonym+antonym co-presence).
     * t: related->s learned AND related->s derived (distinct claims). */
    write_file(path,
               "# AGI-WEB 2\n"
               "# Format: word|definition|example|familiarity|last_seen|"
               "edge_count|(target|type|strength|observed|derived|method)*\n"
               "w|||0.500|1700000000|5|1|2|0.500|1|0|learned|"
               "1|3|0.500|1|0|learned|2|0|0.500|1|0|learned|"
               "2|0|0.500|1|0|learned|3|1|0.500|1|0|learned\n"
               "t|||0.500|1700000000|2|2|3|0.500|1|0|learned|"
               "2|3|0.500|1|1|transitive-closure\n"
               "s|||0.500|1700000000|0\n"
               "a|||0.500|1700000000|0\n");
    char *argv[] = {"test_semantic_web", "ecc", dir, NULL};
    run_child(argv);
}

int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "webload") == 0) {
        assert(argc == 8); /* prog, "webload", dir, 5 report numbers */
        return child_webload(argv[2], atoi(argv[3]), atoi(argv[4]),
                             atoi(argv[5]), atoi(argv[6]), atoi(argv[7]));
    }
    if (argc >= 2 && strcmp(argv[1], "roundtrip") == 0) {
        assert(argc == 3);
        return child_roundtrip(argv[2]);
    }
    if (argc >= 2 && strcmp(argv[1], "build-escape") == 0) {
        assert(argc == 3);
        return child_build_escape(argv[2]);
    }
    if (argc >= 2 && strcmp(argv[1], "savenewline") == 0) {
        assert(argc == 3);
        return child_savenewline(argv[2]);
    }
    if (argc >= 2 && strcmp(argv[1], "keepgood") == 0) {
        assert(argc == 3);
        return child_keepgood(argv[2]);
    }
    if (argc >= 2 && strcmp(argv[1], "evolve") == 0) {
        assert(argc == 3);
        return child_evolve(argv[2]);
    }
    if (argc >= 2 && strcmp(argv[1], "ecc") == 0) {
        assert(argc == 3);
        return child_ecc(argv[2]);
    }

    char tmpl[] = "/tmp/agi-web-test-XXXXXX";
    assert(mkdtemp(tmpl) != NULL);
    strcpy(tmpdir, tmpl);

    /* The parent's own live web lives in a subdir; chdir there first so
     * every save lands in temp, never in the repo checkout. */
    char livedir[300];
    snprintf(livedir, sizeof(livedir), "%s/live", tmpdir);
    make_dir(livedir);
    assert(chdir(livedir) == 0);

    test_link_by_name_direction();
    test_unlink();
    test_escaping_round_trip();
    test_strict_load_children();
    test_newline_rejection();
    test_evolve_child();
    test_ecc_child();

    char cmd[320];
    snprintf(cmd, sizeof(cmd), "rm -rf %s", tmpdir);
    assert(system(cmd) == 0);
    printf("test_semantic_web: PASS\n");
    return 0;
}
