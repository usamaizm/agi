#include "continual_eval.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, msg)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            printf("FAIL: %s (line %d)\n", msg, __LINE__); \
            failures++;                                   \
        }                                                 \
    } while (0)

static void set_cell(ContinualMatrix *m, int stage, int task,
                     uint32_t correct, uint32_t abstained, uint32_t total) {
    m->cells[stage][task].correct = correct;
    m->cells[stage][task].abstained = abstained;
    m->cells[stage][task].total = total;
}

int main(void) {
    /* Hand-computed 3-task matrix, total 100 per cell.
     * R (permille): [800 200 100; 600 900 300; 500 700 950] */
    ContinualMatrix m;
    memset(&m, 0, sizeof(m));
    m.task_count = 3;
    m.synthetic = true;
    m.baseline_permille[0] = 100;
    m.baseline_permille[1] = 100;
    m.baseline_permille[2] = 100;
    set_cell(&m, 0, 0, 80, 0, 100);
    set_cell(&m, 0, 1, 20, 0, 100);
    set_cell(&m, 0, 2, 10, 0, 100);
    set_cell(&m, 1, 0, 60, 0, 100);
    set_cell(&m, 1, 1, 90, 0, 100);
    set_cell(&m, 1, 2, 30, 0, 100);
    set_cell(&m, 2, 0, 50, 10, 100);
    set_cell(&m, 2, 1, 70, 5, 100);
    set_cell(&m, 2, 2, 95, 0, 100);

    ContinualReport r;
    CHECK(continual_evaluate(&m, &r) == CONTINUAL_OK, "evaluate ok");
    CHECK(r.synthetic, "synthetic flag carried through");
    CHECK(r.average_accuracy_permille == 717, "average accuracy 2150/3");
    CHECK(r.backward_transfer_permille == -250, "BWT (-300-200)/2");
    CHECK(r.forward_transfer_valid, "FWT valid for n=3");
    CHECK(r.forward_transfer_permille == 150, "FWT (100+200)/2");
    CHECK(r.forgetting_permille[0] == 300, "forgetting task0");
    CHECK(r.forgetting_permille[1] == 200, "forgetting task1");
    CHECK(r.forgetting_permille[2] == 0, "forgetting last task 0");
    CHECK(r.average_forgetting_permille == 250, "average forgetting");
    CHECK(r.retention_permille[0] == 625, "retention 500/800");
    CHECK(r.retention_permille[1] == 778, "retention 700/900 rounded");
    CHECK(r.retention_permille[2] == 1000, "retention last task");
    /* Abstentions counted: (10+5+0)/300 = 50 permille, and accuracy
     * denominators include them (50/100, not 50/90). */
    CHECK(r.final_abstention_permille == 50, "abstentions counted");
    CHECK(r.final_accuracy_permille[0] == 500, "abstain not dropped");

    /* Single task: no transfer defined, retention exact. */
    ContinualMatrix one;
    memset(&one, 0, sizeof(one));
    one.task_count = 1;
    set_cell(&one, 0, 0, 3, 1, 4);
    CHECK(continual_evaluate(&one, &r) == CONTINUAL_OK, "single ok");
    CHECK(r.average_accuracy_permille == 750, "single accuracy");
    CHECK(!r.forward_transfer_valid, "single FWT invalid");
    CHECK(r.backward_transfer_permille == 0, "single BWT 0");
    CHECK(r.retention_permille[0] == 1000, "single retention");
    CHECK(!r.synthetic, "non-synthetic stays non-synthetic");

    /* Zero diagonal: retention undefined (-1), never 0 or 1000. */
    ContinualMatrix zero;
    memset(&zero, 0, sizeof(zero));
    zero.task_count = 2;
    set_cell(&zero, 0, 0, 0, 0, 10);
    set_cell(&zero, 0, 1, 1, 0, 10);
    set_cell(&zero, 1, 0, 5, 0, 10);
    set_cell(&zero, 1, 1, 9, 0, 10);
    CHECK(continual_evaluate(&zero, &r) == CONTINUAL_OK, "zero diag ok");
    CHECK(r.retention_permille[0] == -1, "zero diag retention undefined");
    CHECK(r.forgetting_permille[0] == 0, "improvement is not forgetting");
    CHECK(r.backward_transfer_permille == 500, "positive BWT");

    /* Fail closed, outputs untouched. */
    ContinualReport sentinel;
    memset(&sentinel, 0xA5, sizeof(sentinel));
    ContinualReport before = sentinel;
    ContinualMatrix bad = m;
    bad.cells[1][1].correct = 95;
    bad.cells[1][1].abstained = 10; /* 95+10 > 100 */
    CHECK(continual_evaluate(&bad, &sentinel) == CONTINUAL_ERR_INVALID,
          "overcount rejected");
    CHECK(memcmp(&sentinel, &before, sizeof(sentinel)) == 0,
          "output untouched on error");
    bad = m;
    bad.task_count = 0;
    CHECK(continual_evaluate(&bad, &sentinel) == CONTINUAL_ERR_RANGE,
          "zero tasks rejected");
    bad = m;
    bad.baseline_permille[1] = 1001;
    CHECK(continual_evaluate(&bad, &sentinel) == CONTINUAL_ERR_RANGE,
          "baseline over permille rejected");
    bad = m;
    bad.cells[0][0].total = 0;
    bad.cells[0][0].correct = 0;
    CHECK(continual_evaluate(&bad, &sentinel) == CONTINUAL_ERR_INVALID,
          "empty cell rejected");
    CHECK(continual_evaluate(NULL, &sentinel) == CONTINUAL_ERR_INVALID,
          "null matrix rejected");
    CHECK(continual_evaluate(&m, NULL) == CONTINUAL_ERR_INVALID,
          "null out rejected");

    /* Synthetic generator: deterministic, labelled, monotone erosion. */
    ContinualMatrix s1, s2;
    CHECK(continual_synthetic_generate(42, 5, 300, &s1) == CONTINUAL_OK,
          "synthetic generate ok");
    CHECK(continual_synthetic_generate(42, 5, 300, &s2) == CONTINUAL_OK,
          "synthetic regenerate ok");
    CHECK(memcmp(&s1, &s2, sizeof(s1)) == 0, "synthetic deterministic");
    CHECK(s1.synthetic, "synthetic always labelled");
    CHECK(continual_evaluate(&s1, &r) == CONTINUAL_OK && r.synthetic,
          "synthetic report labelled");
    CHECK(r.backward_transfer_permille <= 0,
          "interference never helps earlier tasks");
    for (int j = 0; j < 5; j++) {
        int32_t prev = 1001;
        for (int i = j; i < 5; i++) {
            int32_t acc = 0;
            CHECK(continual_cell_accuracy_permille(&s1.cells[i][j],
                                                   &acc) == CONTINUAL_OK,
                  "synthetic cell valid");
            CHECK(acc <= prev, "synthetic erosion monotone");
            prev = acc;
        }
    }
    /* Zero interference: earlier tasks fully retained. */
    CHECK(continual_synthetic_generate(7, 4, 0, &s1) == CONTINUAL_OK,
          "zero interference generate");
    CHECK(continual_evaluate(&s1, &r) == CONTINUAL_OK, "zero interf eval");
    CHECK(r.backward_transfer_permille == 0, "zero interference BWT 0");
    CHECK(r.average_forgetting_permille == 0, "zero interference no forget");
    CHECK(continual_synthetic_generate(1, 0, 0, &s1) == CONTINUAL_ERR_RANGE,
          "synthetic zero tasks rejected");
    CHECK(continual_synthetic_generate(1, 4, 1001, &s1) ==
              CONTINUAL_ERR_RANGE,
          "synthetic interference range rejected");

    /* Replay allocation: proportional, capped, deterministic ties. */
    uint32_t alloc[3] = {99, 99, 99};
    const uint32_t avail1[3] = {10, 30, 60};
    CHECK(continual_replay_allocate(avail1, 3, 10, alloc) == CONTINUAL_OK,
          "replay alloc ok");
    CHECK(alloc[0] == 1 && alloc[1] == 3 && alloc[2] == 6,
          "replay proportional");
    CHECK(continual_replay_allocate(avail1, 3, 1000, alloc) == CONTINUAL_OK,
          "replay over-budget ok");
    CHECK(alloc[0] == 10 && alloc[1] == 30 && alloc[2] == 60,
          "replay capped at availability");
    const uint32_t avail2[3] = {10, 10, 10};
    CHECK(continual_replay_allocate(avail2, 3, 10, alloc) == CONTINUAL_OK,
          "replay tie ok");
    CHECK(alloc[0] == 4 && alloc[1] == 3 && alloc[2] == 3,
          "replay tie toward earlier task");
    CHECK(continual_replay_allocate(avail2, 3, 0, alloc) == CONTINUAL_OK &&
              alloc[0] == 0 && alloc[1] == 0 && alloc[2] == 0,
          "replay zero budget");
    const uint32_t avail3[3] = {0, 0, 5};
    CHECK(continual_replay_allocate(avail3, 3, 3, alloc) == CONTINUAL_OK &&
              alloc[0] == 0 && alloc[1] == 0 && alloc[2] == 3,
          "replay skips empty tasks");
    alloc[0] = 77;
    CHECK(continual_replay_allocate(NULL, 3, 3, alloc) ==
                  CONTINUAL_ERR_INVALID &&
              alloc[0] == 77,
          "replay null rejected untouched");
    CHECK(continual_replay_allocate(avail1, 0, 3, alloc) ==
              CONTINUAL_ERR_RANGE,
          "replay zero tasks rejected");

    if (failures == 0) {
        printf("test_continual_eval: OK\n");
        return 0;
    }
    printf("test_continual_eval: %d failure(s)\n", failures);
    return 1;
}
