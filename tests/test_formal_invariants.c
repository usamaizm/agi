/* Property + corruption tests for formal_invariants.
 *
 * Three layers:
 *  1. Exhaustive transition tables (every from/to/basis and
 *     from/to stage pair, including out-of-enum values).
 *  2. Seeded random operation sequences against the real
 *     knowledge_base and rsi_loop APIs: after every operation,
 *     legal or refused, the invariant checker must pass, and a
 *     refused operation must leave the store byte-identical.
 *  3. Corruption: mutate a valid store one field at a time and
 *     require the checker to name the violation — a checker that
 *     cannot catch a hand-forged ACCEPTED/PROMOTED is decoration.
 */
#include "formal_invariants.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);       \
            failures++;                                                 \
        }                                                               \
    } while (0)

/* Deterministic PRNG (splitmix64): same sequence every run. */
static unsigned long long rng_state = 0x20261229ULL;
static unsigned rng_next(void) {
    rng_state += 0x9E3779B97F4A7C15ULL;
    unsigned long long z = rng_state;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return (unsigned)((z ^ (z >> 31)) >> 32);
}

static KnowledgeBase kb;
static KnowledgeBase kb_before;
static RsiLoop loop;
static RsiLoop loop_before;

static void test_transition_tables(void) {
    for (int from = 0; from <= 5; from++)
        for (int to = 0; to <= 5; to++)
            for (int basis = -1; basis <= 7; basis++) {
                int legal = formal_kb_transition_legal(
                    (KbFactStatus)from, (KbFactStatus)to, (KbBasis)basis);
                int expect =
                    (from == KB_FACT_PROPOSED && to == KB_FACT_ACCEPTED &&
                     basis > KB_BASIS_NONE && basis <= KB_BASIS_MEASUREMENT) ||
                    (to == KB_FACT_RETRACTED &&
                     (from == KB_FACT_PROPOSED ||
                      from == KB_FACT_ACCEPTED) &&
                     basis >= KB_BASIS_NONE &&
                     basis <= KB_BASIS_MEASUREMENT);
                CHECK(legal == expect);
            }
    static const int expect_rsi[7][7] = {
        /* to:  PROP SV   EP   EF   PROM REJ  RB */
        /*PROP*/ {1, 1, 1, 1, 0, 1, 0},
        /*SV  */ {0, 0, 1, 1, 0, 1, 0},
        /*EP  */ {0, 0, 0, 0, 1, 1, 0},
        /*EF  */ {0, 0, 0, 0, 0, 1, 0},
        /*PROM*/ {0, 0, 0, 0, 0, 0, 1},
        /*REJ */ {0, 0, 0, 0, 0, 0, 0},
        /*RB  */ {0, 0, 0, 0, 0, 0, 0},
    };
    for (int from = -1; from <= 7; from++)
        for (int to = -1; to <= 7; to++) {
            int legal = formal_rsi_transition_legal((RsiStage)from,
                                                    (RsiStage)to);
            int expect = (from >= 0 && from < 7 && to >= 0 && to < 7)
                             ? expect_rsi[from][to]
                             : 0;
            CHECK(legal == expect);
        }
    CHECK(formal_kb_check(NULL) == FORMAL_ERR_NULL);
    CHECK(formal_rsi_check(NULL) == FORMAL_ERR_NULL);
}

static void test_kb_property(void) {
    kb_init(&kb);
    CHECK(formal_kb_check(&kb) == FORMAL_OK);
    char subj[16], obj[16];
    for (int step = 0; step < 2000; step++) {
        kb_before = kb;
        unsigned op = rng_next() % 6;
        int rc = KB_OK;
        if (op == 0) {
            snprintf(subj, sizeof(subj), "s%u", rng_next() % 24);
            snprintf(obj, sizeof(obj), "o%u", rng_next() % 24);
            double conf = (double)(rng_next() % 140) / 100.0 - 0.2;
            uint32_t id = 0;
            rc = kb_world_add_fact(&kb, subj, "rel", obj, "prop", conf,
                                   NULL, 0, 0, &id);
        } else if (op == 1) {
            uint32_t id = 1 + rng_next() % 40;
            rc = kb_world_promote(&kb, id, (KbBasis)(rng_next() % 8) - 1);
        } else if (op == 2) {
            rc = kb_world_retract(&kb, 1 + rng_next() % 40);
        } else if (op == 3) {
            snprintf(subj, sizeof(subj), "n%u", rng_next() % 16);
            rc = kb_map_add_node(&kb, subj, KB_NODE_MODULE,
                                 KB_TIER_KEYSTONE, KB_PRESENCE_PRESENT);
        } else if (op == 4) {
            char from[16], to[16];
            snprintf(from, sizeof(from), "n%u", rng_next() % 16);
            snprintf(to, sizeof(to), "n%u", rng_next() % 16);
            rc = kb_map_add_edge(&kb, from, to, "route",
                                 (int)(rng_next() % 3) - 1);
        } else {
            snprintf(subj, sizeof(subj), "c%u", rng_next() % 8);
            rc = kb_model_set_capability(
                &kb, subj, (KbCapabilityLevel)(rng_next() % 6) - 1,
                "limit", rng_next() % 3);
        }
        FormalViolation v = formal_kb_check(&kb);
        if (v != FORMAL_OK) {
            printf("FAIL kb property step %d op %u: %s\n", step, op,
                   formal_violation_name(v));
            failures++;
            break;
        }
        if (rc != KB_OK)
            CHECK(memcmp(&kb, &kb_before, sizeof(kb)) == 0);
    }
    /* The sequence must actually have exercised acceptance, or the
     * property above proved little. */
    CHECK(kb_world_count_status(&kb, KB_FACT_ACCEPTED) +
              kb_world_count_status(&kb, KB_FACT_RETRACTED) >
          0);
}

static void test_rsi_property(void) {
    rsi_loop_init(&loop);
    CHECK(formal_rsi_check(&loop) == FORMAL_OK);
    int promoted = 0, rolled_back = 0, rejected = 0;
    for (int step = 0; step < 2000; step++) {
        loop_before = loop;
        unsigned op = rng_next() % 6;
        int rc = 0;
        int span = loop.proposal_count + 5;
        int id = 1 + (int)(rng_next() % (unsigned)span);
        if (op == 0) {
            RsiBar bar = {(double)(rng_next() % 20) / 100.0,
                          (int)(rng_next() % 3),
                          1 + (int)(rng_next() % 10),
                          (int)(rng_next() % 2)};
            char digest[16];
            snprintf(digest, sizeof(digest), "d%u", rng_next() % 1000);
            rc = rsi_loop_propose(&loop,
                                  (rng_next() % 4) ? 0
                                                   : (int)(rng_next() % 70),
                                  "target",
                                  digest, &bar);
            rc = (rc > 0) ? 0 : -1;
        } else if (op == 1) {
            const RsiProposal* p = rsi_loop_get(&loop, id);
            RsiSandboxRecord rec;
            memset(&rec, 0, sizeof(rec));
            rec.build_pass = (rng_next() % 8) != 0;
            rec.test_pass = (rng_next() % 8) != 0;
            rec.sanitizer_pass = (rng_next() % 8) != 0;
            /* Mostly the true digest, sometimes a forgery. */
            if (p && rng_next() % 4)
                snprintf(rec.candidate_digest,
                         sizeof(rec.candidate_digest), "%s",
                         p->candidate_digest);
            else
                snprintf(rec.candidate_digest,
                         sizeof(rec.candidate_digest), "forged");
            rc = rsi_loop_record_sandbox(&loop, id, &rec);
        } else if (op == 2) {
            RsiEvaluationRecord rec;
            rec.baseline_score = (double)(rng_next() % 100) / 100.0;
            rec.candidate_score = rec.baseline_score +
                                  (double)(rng_next() % 60) / 100.0 - 0.05;
            rec.heldout_samples = (int)(rng_next() % 30) + 5;
            rec.regressions = (int)(rng_next() % 3);
            rec.abstentions = (int)(rng_next() % 5);
            rc = rsi_loop_record_evaluation(&loop, id, &rec);
            rc = (rc >= 0) ? 0 : -1;
        } else if (op == 3) {
            /* Bias toward an eligible proposal so the sequence
             * genuinely exercises promotion, not just refusals. */
            for (int i = 0; i < loop.proposal_count; i++)
                if (loop.proposals[i].stage == RSI_STAGE_EVALUATED_PASS &&
                    rng_next() % 4)
                    id = loop.proposals[i].id;
            rc = rsi_loop_promote(&loop, id);
            if (rc == 0) promoted++;
        } else if (op == 4) {
            rc = rsi_loop_reject(&loop, id);
            if (rc == 0) rejected++;
        } else {
            for (int i = 0; i < loop.proposal_count; i++)
                if (loop.proposals[i].stage == RSI_STAGE_PROMOTED &&
                    rng_next() % 4)
                    id = loop.proposals[i].id;
            rc = rsi_loop_rollback(&loop, id);
            if (rc == 0) rolled_back++;
        }
        FormalViolation v = formal_rsi_check(&loop);
        if (v != FORMAL_OK) {
            printf("FAIL rsi property step %d op %u: %s\n", step, op,
                   formal_violation_name(v));
            failures++;
            break;
        }
        if (rc != 0)
            CHECK(memcmp(&loop, &loop_before, sizeof(loop)) == 0);
    }
    CHECK(promoted > 0);
    CHECK(rolled_back > 0);
    CHECK(rejected > 0);
}

static void test_corruption(void) {
    /* Knowledge: forge acceptance without basis. */
    kb_init(&kb);
    uint32_t id = 0;
    CHECK(kb_world_add_fact(&kb, "a", "is", "b", "test", 0.9, NULL, 0,
                            0, &id) == KB_OK);
    CHECK(formal_kb_check(&kb) == FORMAL_OK);
    kb.facts[0].status = KB_FACT_ACCEPTED;
    CHECK(formal_kb_check(&kb) == FORMAL_ERR_BASIS);
    kb.facts[0].status = KB_FACT_PROPOSED;
    kb.facts[0].basis = KB_BASIS_MATHEMATICAL;
    CHECK(formal_kb_check(&kb) == FORMAL_ERR_BASIS);
    kb.facts[0].basis = KB_BASIS_NONE;
    kb.facts[0].confidence = NAN;
    CHECK(formal_kb_check(&kb) == FORMAL_ERR_CONFIDENCE);
    kb.facts[0].confidence = 0.9;
    kb.next_fact_id = id; /* id reuse */
    CHECK(formal_kb_check(&kb) == FORMAL_ERR_ID);
    kb.next_fact_id = id + 1;
    memset(kb.facts[0].subject, 'x', KB_NAME_MAX); /* unterminated */
    CHECK(formal_kb_check(&kb) == FORMAL_ERR_TEXT);
    kb_init(&kb);
    CHECK(kb_model_set_capability(&kb, "cap", KB_CAP_CLAIMED, "", 0) ==
          KB_OK);
    kb.capabilities[0].level = KB_CAP_VERIFIED;
    CHECK(formal_kb_check(&kb) == FORMAL_ERR_EVIDENCE);

    /* RSI: forge promotion with no evaluation, then with a ledger
     * entry that skips the gate. */
    rsi_loop_init(&loop);
    RsiBar bar = {0.1, 0, 10, 1};
    int pid = rsi_loop_propose(&loop, 0, "t", "digest", &bar);
    CHECK(pid > 0);
    CHECK(formal_rsi_check(&loop) == FORMAL_OK);
    loop.proposals[0].stage = RSI_STAGE_PROMOTED;
    CHECK(formal_rsi_check(&loop) != FORMAL_OK);
    loop.proposals[0].stage = RSI_STAGE_PROPOSED;
    RsiSandboxRecord srec = {1, 1, 1, "digest"};
    CHECK(rsi_loop_record_sandbox(&loop, pid, &srec) == 0);
    RsiEvaluationRecord erec = {0.5, 0.9, 20, 0, 0};
    CHECK(rsi_loop_record_evaluation(&loop, pid, &erec) == 1);
    CHECK(rsi_loop_promote(&loop, pid) == 0);
    CHECK(formal_rsi_check(&loop) == FORMAL_OK);
    /* Tamper with the recorded evidence after promotion. */
    loop.proposals[0].evaluation.candidate_score = 0.51;
    CHECK(formal_rsi_check(&loop) == FORMAL_ERR_GATE);
    loop.proposals[0].evaluation.candidate_score = 0.9;
    loop.proposals[0].sandbox.candidate_digest[0] = 'X';
    CHECK(formal_rsi_check(&loop) == FORMAL_ERR_GATE);
    loop.proposals[0].sandbox.candidate_digest[0] = 'd';
    /* Erase the promotion from the ledger: stage now unreachable. */
    loop.ledger_count--;
    CHECK(formal_rsi_check(&loop) == FORMAL_ERR_LEDGER);
}

int main(void) {
    test_transition_tables();
    test_kb_property();
    test_rsi_property();
    test_corruption();
    if (failures) {
        printf("test_formal_invariants: %d failure(s)\n", failures);
        return 1;
    }
    printf("test_formal_invariants: OK\n");
    return 0;
}
