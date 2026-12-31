#include "substrate_callers.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "hypothesis_engine.h"
#include "learning_evaluator.h"
#include "reflexes.h"
#include "runtime_orchestrator.h"

/* Parse one finite double at *cursor, advancing past it. The token
 * must end at whitespace or end-of-string. Returns 0 or -1. */
static int parse_double(const char **cursor, double *out) {
    if (!cursor || !*cursor || !out) return -1;
    const char *p = *cursor;
    while (isspace((unsigned char)*p)) p++;
    if (!*p) return -1;
    errno = 0;
    char *end = NULL;
    double value = strtod(p, &end);
    if (errno == ERANGE || end == p || !isfinite(value)) return -1;
    if (*end && !isspace((unsigned char)*end)) return -1;
    *out = value;
    *cursor = end;
    return 0;
}

int substrate_callers_hypothesis_evaluate(
    const char *args, SubstrateHypothesisResult *out) {
    if (!args || !out) return -1;
    memset(out, 0, sizeof(*out));
    const char *cursor = args;
    double supports = 0.0, refutes = 0.0;
    if (parse_double(&cursor, &supports) != 0 ||
        parse_double(&cursor, &refutes) != 0)
        return -1;
    if (supports < 0.0 || supports > 1.0 || refutes < 0.0 ||
        refutes > 1.0)
        return -1;
    while (isspace((unsigned char)*cursor)) cursor++;
    if (!*cursor) return -1;

    HypothesisEngine engine;
    hypothesis_engine_init(&engine);
    uint32_t id = hypothesis_add(&engine, cursor);
    if (!id) return -1;
    if (supports > 0.0 &&
        !hypothesis_add_evidence(&engine, id, EVIDENCE_SUPPORTS, supports,
                                 "caller-supplied-supports"))
        return -1;
    if (refutes > 0.0 &&
        !hypothesis_add_evidence(&engine, id, EVIDENCE_REFUTES, refutes,
                                 "caller-supplied-refutes"))
        return -1;
    const Hypothesis *hypothesis = hypothesis_get(&engine, id);
    if (!hypothesis) return -1;
    out->status = (SubstrateHypothesisStatus)hypothesis->status;
    out->support_weight = hypothesis->support_weight;
    out->refute_weight = hypothesis->refute_weight;
    out->evidence_count = hypothesis->evidence_count;
    return 0;
}

const char *substrate_callers_hypothesis_status_name(
    SubstrateHypothesisStatus status) {
    switch (status) {
        case SUBSTRATE_HYPOTHESIS_SUPPORTED: return "SUPPORTED";
        case SUBSTRATE_HYPOTHESIS_REFUTED: return "REFUTED";
        case SUBSTRATE_HYPOTHESIS_MIXED: return "MIXED";
        case SUBSTRATE_HYPOTHESIS_OPEN:
        default: return "OPEN";
    }
}

int substrate_callers_learning_evaluate(const char *args,
                                        SubstrateLearningResult *out) {
    if (!args || !out) return -1;
    memset(out, 0, sizeof(*out));
    const char *cursor = args;
    double min_samples_value = 0.0, min_improvement = 0.0,
           max_regression = 0.0;
    if (parse_double(&cursor, &min_samples_value) != 0 ||
        parse_double(&cursor, &min_improvement) != 0 ||
        parse_double(&cursor, &max_regression) != 0)
        return -1;
    if (min_samples_value < 1.0 ||
        min_samples_value > (double)LEARNING_EVAL_MAX ||
        min_samples_value != (double)(size_t)min_samples_value ||
        min_improvement < 0.0 || max_regression < 0.0)
        return -1;

    LearningEvaluator evaluator;
    learning_evaluator_init(&evaluator, (size_t)min_samples_value,
                            min_improvement);
    if (!learning_evaluator_set_max_regression(&evaluator, max_regression))
        return -1;

    size_t samples = 0;
    for (;;) {
        while (isspace((unsigned char)*cursor)) cursor++;
        if (!*cursor) break;
        errno = 0;
        char *end = NULL;
        double baseline = strtod(cursor, &end);
        if (errno == ERANGE || end == cursor || !isfinite(baseline) ||
            *end != ':')
            return -1;
        const char *candidate_text = end + 1;
        errno = 0;
        double candidate = strtod(candidate_text, &end);
        if (errno == ERANGE || end == candidate_text ||
            !isfinite(candidate))
            return -1;
        if (*end && !isspace((unsigned char)*end)) return -1;
        if (!learning_evaluator_add(&evaluator, baseline, candidate))
            return -1;
        samples++;
        cursor = end;
    }
    if (samples == 0) return -1;

    double mean_delta = 0.0;
    LearningDecision decision =
        learning_evaluator_decide(&evaluator, &mean_delta);
    out->decision = (SubstrateLearningDecision)decision;
    out->mean_delta = mean_delta;
    out->samples = samples;
    return 0;
}

const char *substrate_callers_learning_decision_name(
    SubstrateLearningDecision decision) {
    switch (decision) {
        case SUBSTRATE_LEARNING_PROMOTE: return "PROMOTE";
        case SUBSTRATE_LEARNING_REJECT: return "REJECT";
        case SUBSTRATE_LEARNING_HOLD:
        default: return "HOLD";
    }
}

int substrate_callers_reflex(const char *text, char *output,
                             size_t output_capacity) {
    if (!text || !text[0] || !output || output_capacity == 0) return -1;
    output[0] = '\0';
    reflexes_init();
    int matched = reflexes_fire(text, output, (int)output_capacity);
    reflexes_clear();
    if (!matched) output[0] = '\0';
    return matched ? 1 : 0;
}

int substrate_callers_run_runtime(const SubstrateRuntimeComponent *components,
                                  size_t count, const char **failed_name) {
    if (failed_name) *failed_name = NULL;
    if (!components || count == 0 || count > RUNTIME_ORCHESTRATOR_MAX)
        return -1;
    RuntimeOrchestrator runtime;
    runtime_orchestrator_init(&runtime);
    for (size_t i = 0; i < count; i++) {
        if (runtime_orchestrator_register(
                &runtime, components[i].name, components[i].context,
                components[i].start, components[i].step,
                components[i].stop) < 0) {
            if (failed_name) *failed_name = components[i].name;
            return -1;
        }
    }
    int rc = runtime_orchestrator_start(&runtime);
    if (rc != 0) {
        if (failed_name && runtime.failed_index < count)
            *failed_name = components[runtime.failed_index].name;
        return rc;
    }
    rc = runtime_orchestrator_step(&runtime);
    if (rc != 0) {
        /* Step failure already stopped started components in
         * reverse order inside the orchestrator. */
        if (failed_name && runtime.failed_index < count)
            *failed_name = components[runtime.failed_index].name;
        return rc;
    }
    runtime_orchestrator_stop(&runtime);
    return 0;
}
