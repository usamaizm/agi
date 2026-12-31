#include "substrate_callers.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_hypothesis(void) {
    SubstrateHypothesisResult result;
    assert(substrate_callers_hypothesis_evaluate(
               "0.7 0 cache reduces latency", &result) == 0);
    assert(result.status == SUBSTRATE_HYPOTHESIS_SUPPORTED);
    assert(result.evidence_count == 1);
    assert(fabs(result.support_weight - 0.7) < 1e-9);

    assert(substrate_callers_hypothesis_evaluate(
               "0.7 0.4 cache reduces latency", &result) == 0);
    assert(result.status == SUBSTRATE_HYPOTHESIS_MIXED);
    assert(result.evidence_count == 2);

    assert(substrate_callers_hypothesis_evaluate("0 0 untested claim",
                                                 &result) == 0);
    assert(result.status == SUBSTRATE_HYPOTHESIS_OPEN);
    assert(result.evidence_count == 0);

    /* Fail closed: out-of-range, non-finite, missing statement. */
    assert(substrate_callers_hypothesis_evaluate("1.5 0 claim",
                                                 &result) == -1);
    assert(substrate_callers_hypothesis_evaluate("nan 0 claim",
                                                 &result) == -1);
    assert(substrate_callers_hypothesis_evaluate("0.5 0", &result) == -1);
    assert(substrate_callers_hypothesis_evaluate("", &result) == -1);
    assert(substrate_callers_hypothesis_evaluate(NULL, &result) == -1);
}

static void test_learning_evaluator(void) {
    SubstrateLearningResult result;
    assert(substrate_callers_learning_evaluate(
               "3 0.1 0 1:1.2 1:1.1 1:1.3", &result) == 0);
    assert(result.decision == SUBSTRATE_LEARNING_PROMOTE);
    assert(result.samples == 3);
    assert(result.mean_delta > 0.1);

    /* Too few samples: HOLD, never a lowered bar. */
    assert(substrate_callers_learning_evaluate("3 0.1 0 1:2",
                                               &result) == 0);
    assert(result.decision == SUBSTRATE_LEARNING_HOLD);

    /* A material regression rejects despite a positive mean. */
    assert(substrate_callers_learning_evaluate(
               "2 0.05 0.02 0.8:0.95 0.9:0.7", &result) == 0);
    assert(result.decision == SUBSTRATE_LEARNING_REJECT);

    assert(substrate_callers_learning_evaluate("2 0.1 0 1-2 1:2",
                                               &result) == -1);
    assert(substrate_callers_learning_evaluate("0 0.1 0 1:2",
                                               &result) == -1);
    assert(substrate_callers_learning_evaluate("2.5 0.1 0 1:2 1:2",
                                               &result) == -1);
    assert(substrate_callers_learning_evaluate("2 0.1 0", &result) == -1);
    assert(substrate_callers_learning_evaluate("2 -0.1 0 1:2 1:2",
                                               &result) == -1);
}

static void test_reflex(void) {
    char output[256];
    assert(substrate_callers_reflex("hello there", output,
                                    sizeof(output)) == 1);
    assert(output[0] != '\0');
    /* Word boundaries: "hi" must not fire inside "this". */
    assert(substrate_callers_reflex("this is a test", output,
                                    sizeof(output)) == 0);
    assert(output[0] == '\0');
    assert(substrate_callers_reflex("quantum chromodynamics", output,
                                    sizeof(output)) == 0);
    assert(substrate_callers_reflex("", output, sizeof(output)) == -1);
    assert(substrate_callers_reflex(NULL, output, sizeof(output)) == -1);
}

typedef struct {
    char order[64];
    size_t used;
    int fail_start;
    int fail_step;
} RuntimeTrace;

static void trace_push(RuntimeTrace *trace, char mark) {
    trace->order[trace->used++] = mark;
    trace->order[trace->used] = '\0';
}
static int trace_start_a(void *context) {
    trace_push(context, 'A');
    return 0;
}
static int trace_start_b(void *context) {
    RuntimeTrace *trace = context;
    trace_push(trace, 'B');
    return trace->fail_start ? -5 : 0;
}
static int trace_step(void *context) {
    RuntimeTrace *trace = context;
    trace_push(trace, 'S');
    return trace->fail_step ? -6 : 0;
}
static void trace_stop_a(void *context) { trace_push(context, 'a'); }
static void trace_stop_b(void *context) { trace_push(context, 'b'); }

static void test_runtime(void) {
    RuntimeTrace trace = {0};
    const SubstrateRuntimeComponent components[] = {
        {"first", &trace, trace_start_a, NULL, trace_stop_a},
        {"second", &trace, trace_start_b, NULL, trace_stop_b},
        {"reactor", &trace, NULL, trace_step, NULL},
    };
    const char *failed = NULL;
    assert(substrate_callers_run_runtime(components, 3, &failed) == 0);
    /* Start in order, step, stop started in reverse order. */
    assert(strcmp(trace.order, "ABSba") == 0);

    /* Start failure unwinds already-started components. */
    memset(&trace, 0, sizeof(trace));
    trace.fail_start = 1;
    assert(substrate_callers_run_runtime(components, 3, &failed) == -5);
    assert(failed && strcmp(failed, "second") == 0);
    assert(strcmp(trace.order, "ABa") == 0);

    /* Step failure also stops started components in reverse. */
    memset(&trace, 0, sizeof(trace));
    trace.fail_step = 1;
    assert(substrate_callers_run_runtime(components, 3, &failed) == -6);
    assert(failed && strcmp(failed, "reactor") == 0);
    assert(strcmp(trace.order, "ABSba") == 0);

    assert(substrate_callers_run_runtime(NULL, 0, &failed) == -1);
    const SubstrateRuntimeComponent empty[] = {
        {"empty", NULL, NULL, NULL, NULL},
    };
    assert(substrate_callers_run_runtime(empty, 1, &failed) == -1);
}

int main(void) {
    test_hypothesis();
    test_learning_evaluator();
    test_reflex();
    test_runtime();
    puts("substrate callers tests passed");
    return 0;
}
