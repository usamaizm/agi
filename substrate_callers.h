#ifndef SUBSTRATE_CALLERS_H
#define SUBSTRATE_CALLERS_H

/*
 * substrate_callers — production callers for substrates that landed
 * caller-less (hypothesis_engine, learning_evaluator,
 * runtime_orchestrator, reflexes). Called from main.c:
 *   agi hypothesis evaluate <supports> <refutes> <statement...>
 *   agi learning-evaluator <min_samples> <min_improvement>
 *       <max_regression> <baseline:candidate>...
 *   agi reflex <text...>
 *   agi run --mode ... -> runtime_orchestrator lifecycle
 *
 * Honest limits: hypothesis/learning-evaluator inputs are entirely
 * caller-supplied and evaluated in-process only; nothing is
 * persisted, promoted, or written to the knowledge graph, and a
 * SUPPORTED hypothesis or PROMOTE decision is a statement about the
 * supplied numbers, not verified knowledge. Reflex responses are
 * canned pattern matches, not knowledge. This header deliberately
 * does not include hypothesis_engine.h: its Hypothesis type name
 * collides with cognition.h's Hypothesis.
 */

#include <stddef.h>

typedef enum {
    SUBSTRATE_HYPOTHESIS_OPEN = 0,
    SUBSTRATE_HYPOTHESIS_SUPPORTED,
    SUBSTRATE_HYPOTHESIS_REFUTED,
    SUBSTRATE_HYPOTHESIS_MIXED
} SubstrateHypothesisStatus;

typedef struct {
    SubstrateHypothesisStatus status;
    double support_weight;
    double refute_weight;
    size_t evidence_count;
} SubstrateHypothesisResult;

/* Evaluate one statement against caller-supplied evidence weights
 * in [0,1]; a zero weight means no evidence on that side. Returns
 * 0, or -1 fail-closed on malformed input. */
int substrate_callers_hypothesis_evaluate(
    const char *args, SubstrateHypothesisResult *out);
const char *substrate_callers_hypothesis_status_name(
    SubstrateHypothesisStatus status);

typedef enum {
    SUBSTRATE_LEARNING_HOLD = 0,
    SUBSTRATE_LEARNING_PROMOTE,
    SUBSTRATE_LEARNING_REJECT
} SubstrateLearningDecision;

typedef struct {
    SubstrateLearningDecision decision;
    double mean_delta;
    size_t samples;
} SubstrateLearningResult;

/* Decide over caller-supplied baseline:candidate pairs. PROMOTE is
 * a decision about the supplied numbers only; nothing is promoted.
 * Returns 0, or -1 fail-closed on malformed input. */
int substrate_callers_learning_evaluate(const char *args,
                                        SubstrateLearningResult *out);
const char *substrate_callers_learning_decision_name(
    SubstrateLearningDecision decision);

/* Fire the canned reflex patterns at text. Returns 1 on a match
 * (response written), 0 on no match (abstention, output empty),
 * or -1 on invalid input. */
int substrate_callers_reflex(const char *text, char *output,
                             size_t output_capacity);

/* Runtime lifecycle component. Any callback may be NULL (a
 * lifecycle-only component has no step; the reactor has no
 * start/stop), but at least one must be present. */
typedef int (*SubstrateRuntimeFn)(void *context);
typedef void (*SubstrateRuntimeStopFn)(void *context);
typedef struct {
    const char *name;
    void *context;
    SubstrateRuntimeFn start;
    SubstrateRuntimeFn step;
    SubstrateRuntimeStopFn stop;
} SubstrateRuntimeComponent;

/* Register components, start them in order, step them in order,
 * and stop started components in reverse order — including
 * unwinding already-started components when a start or step fails.
 * Returns 0, or the failing callback's code / -1 on invalid input.
 * On failure, failed_name (if given) names the component. */
int substrate_callers_run_runtime(const SubstrateRuntimeComponent *components,
                                  size_t count, const char **failed_name);

#endif
