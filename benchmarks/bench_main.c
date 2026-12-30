/* Local benchmark runner: reasoning consult + RSI record cycle.
 *
 * Workloads are synthetic fixtures, labelled as such in the output:
 * the reasoning chain runs over fixture assertions inserted directly
 * as ACCEPTED (the same fixture style as tests/test_reasoning_query.c;
 * production entry is PROPOSED-only and nothing here promotes
 * knowledge), and the RSI cycle exercises the proposal-loop record
 * substrate only (it executes and integrates nothing). Timings say
 * how long these code paths take on this machine, nothing more.
 * Build time and `agi status` process timing live in
 * benchmarks/run_local_bench.sh. See docs/BENCHMARKS.md.
 */
#include "bench_harness.h"
#include "knowledge_graph.h"
#include "reasoning.h"
#include "rsi_loop.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* reasoning_module() needs this contract symbol; the benchmark
 * exercises state-level APIs and does not initialize a runtime
 * module (same stub as tests/test_reasoning_query.c). */
void module_create(Module* module, const char* name, void* state,
                   ModuleInit init, ModuleRun run, ModuleCleanup cleanup) {
    (void)module; (void)name; (void)state;
    (void)init; (void)run; (void)cleanup;
}

#define CHAIN_HOPS 8

static int add_fixture(const char* s, const char* p, const char* o) {
    Assertion a;
    memset(&a, 0, sizeof(a));
    strcpy(a.subject, s);
    strcpy(a.predicate, p);
    strcpy(a.object, o);
    a.category = ASSERT_INTERPRETIVE;
    a.source_type = SRC_TEXT_PARSE;
    strcpy(a.source_id, "bench-fixture");
    strcpy(a.method, "fixture");
    a.episode_id = -1;
    a.confidence = 0.95f;
    a.status = ASSERT_ACCEPTED; /* synthetic fixture, see header note */
    a.supersedes_id = -1;
    a.retracts_id = -1;
    return kg_assert_add(&a) > 0 ? 0 : -1;
}

/* One 8-hop chain consult. A fresh ReasoningState per iteration is
 * part of the measured cost (consult writes bounded state), and is
 * disclosed in docs/BENCHMARKS.md. */
static uint64_t workload_reasoning_chain(void* ctx) {
    (void)ctx;
    ReasoningState r;
    reasoning_init(&r);
    ReasoningChainAnswer ans;
    if (reasoning_consult_chain(&r, "n0", "is_a", "n8", CHAIN_HOPS,
                                &ans) != 0)
        return 0;
    return (uint64_t)(ans.found + ans.hop_count) +
           (uint64_t)(ans.strength * 1000.0f);
}

/* One full RSI record cycle on a fresh loop: propose with a
 * pre-registered bar, record sandbox, record held-out evaluation,
 * promote, roll back. Record-keeping substrate only. */
static uint64_t workload_rsi_cycle(void* ctx) {
    (void)ctx;
    RsiLoop loop;
    rsi_loop_init(&loop);
    RsiBar bar = {0.05, 0, 100, 1};
    int id = rsi_loop_propose(&loop, 0, "bench-target", "bench-digest",
                              &bar);
    if (id < 0) return 0;
    RsiSandboxRecord sandbox;
    memset(&sandbox, 0, sizeof(sandbox));
    sandbox.build_pass = sandbox.test_pass = sandbox.sanitizer_pass = 1;
    strcpy(sandbox.candidate_digest, "bench-digest");
    if (rsi_loop_record_sandbox(&loop, id, &sandbox) != 0) return 0;
    RsiEvaluationRecord ev = {0.50, 0.60, 200, 0, 3};
    if (rsi_loop_record_evaluation(&loop, id, &ev) != 1) return 0;
    if (rsi_loop_promote(&loop, id) != 0) return 0;
    if (rsi_loop_rollback(&loop, id) != 0) return 0;
    return (uint64_t)rsi_loop_ledger_count(&loop);
}

static void print_stats(const char* name, const BenchStats* s,
                        uint64_t sink) {
    printf("bench workload=%s samples=%zu min_ns=%llu median_ns=%llu "
           "mean_ns=%.1f max_ns=%llu sink=%llu\n",
           name, s->samples,
           (unsigned long long)s->min_ns,
           (unsigned long long)s->median_ns, s->mean_ns,
           (unsigned long long)s->max_ns,
           (unsigned long long)sink);
}

int main(int argc, char** argv) {
    size_t iterations = 2000;
    if (argc > 2) {
        fprintf(stderr, "usage: %s [iterations]\n", argv[0]);
        return 2;
    }
    if (argc == 2) {
        char* end = NULL;
        long v = strtol(argv[1], &end, 10);
        if (!end || *end != '\0' || v <= 0 ||
            (unsigned long)v > BENCH_MAX_SAMPLES) {
            fprintf(stderr, "iterations must be 1..%d\n",
                    BENCH_MAX_SAMPLES);
            return 2;
        }
        iterations = (size_t)v;
    }
    size_t warmup = iterations / 10 + 1;

    if (kg_init() != 0) {
        fprintf(stderr, "kg_init failed\n");
        return 1;
    }
    for (int i = 0; i < CHAIN_HOPS; i++) {
        char from[16], to[16];
        snprintf(from, sizeof(from), "n%d", i);
        snprintf(to, sizeof(to), "n%d", i + 1);
        if (add_fixture(from, "is_a", to) != 0) {
            fprintf(stderr, "fixture insert failed\n");
            kg_cleanup();
            return 1;
        }
    }

    BenchStats stats;
    uint64_t sink = 0;
    int rc = bench_run(workload_reasoning_chain, NULL, warmup,
                       iterations, &stats, &sink);
    if (rc != 0 || sink == 0) {
        fprintf(stderr, "reasoning_chain workload failed\n");
        kg_cleanup();
        return 1;
    }
    print_stats("reasoning_chain_8hop_fixture", &stats, sink);

    rc = bench_run(workload_rsi_cycle, NULL, warmup, iterations,
                   &stats, &sink);
    if (rc != 0 || sink == 0) {
        fprintf(stderr, "rsi_cycle workload failed\n");
        kg_cleanup();
        return 1;
    }
    print_stats("rsi_record_cycle", &stats, sink);

    kg_cleanup();
    return 0;
}
