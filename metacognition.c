#include "metacognition.h"
#include "calibration.h"
#include "clock.h"
#include <stdio.h>
#include <string.h>

static MetacognitionState state = {0};

void metacognition_init(void* state_ptr) {
    MetacognitionState* s = (MetacognitionState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(MetacognitionState));
    s->abstain_threshold = 0.5f;
    s->abstain_brier_limit = 0.25f;
    s->abstain_min_samples = 10;
    s->prediction_timeout_ms = 60000;
}

void metacognition_run(void* state_ptr) {
    MetacognitionState* s = (MetacognitionState*)state_ptr;
    if (!s) return;
    int64_t now = clock_now_ms();
    for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
        OpenPrediction* p = &s->open[i];
        if (!p->active) continue;
        if (now - p->opened_ms > s->prediction_timeout_ms) {
            p->active = 0;   /* expired is not wrong: never sent to calibration */
            s->open_count--;
            s->expired_predictions++;
        }
    }
}

void metacognition_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void metacognition_observe_prediction(long prediction_id, float confidence, const char* source_module) {
    for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
        OpenPrediction* p = &state.open[i];
        if (p->active) continue;
        p->prediction_id = prediction_id;
        p->confidence = confidence;
        if (source_module) {
            strncpy(p->source, source_module, sizeof(p->source) - 1);
            p->source[sizeof(p->source) - 1] = '\0';
        } else {
            p->source[0] = '\0';
        }
        p->opened_ms = clock_now_ms();
        p->active = 1;
        state.open_count++;
        state.predictions_observed++;
        return;
    }
    state.dropped_predictions++;
    AGI_REPORT(AGI_ERR_FULL, "metacognition_observe_prediction: open table full");
}

void metacognition_observe_outcome(long prediction_id, int correct) {
    for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
        OpenPrediction* p = &state.open[i];
        if (!p->active || p->prediction_id != prediction_id) continue;
        calibration_record(p->prediction_id, p->confidence, correct, p->source);
        p->active = 0;
        state.open_count--;
        state.outcomes_observed++;
        return;
    }
    state.orphan_outcomes++;   /* confidence unknown: counted, not recorded */
}

bool metacognition_prediction_open(long prediction_id) {
    for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
        OpenPrediction* p = &state.open[i];
        if (p->active && p->prediction_id == prediction_id) return true;
    }
    return false;
}

bool metacognition_should_abstain(const char* query_kind, float confidence, char* reason_out, size_t reason_max) {
    if (query_kind) {
        long samples = calibration_count_for(query_kind);
        float brier = calibration_brier_for(query_kind);
        if (samples >= state.abstain_min_samples && brier > state.abstain_brier_limit) {
            if (reason_out && reason_max > 0) {
                snprintf(reason_out, reason_max,
                         "source '%s' calibration poor: brier %.3f over %ld predictions",
                         query_kind, (double)brier, samples);
            }
            state.abstentions++;
            return true;
        }
    }
    if (confidence < state.abstain_threshold) {
        if (reason_out && reason_max > 0) {
            snprintf(reason_out, reason_max, "confidence %.3f below threshold %.3f",
                     (double)confidence, (double)state.abstain_threshold);
        }
        state.abstentions++;
        return true;
    }
    if (reason_out && reason_max > 0) {
        snprintf(reason_out, reason_max, "ok");
    }
    return false;
}

void metacognition_set_abstain_threshold(float threshold) {
    if (threshold < 0.0f) threshold = 0.0f;
    if (threshold > 1.0f) threshold = 1.0f;
    state.abstain_threshold = threshold;
}

void metacognition_record_impasse(const char* raw_input) {
    state.impasse_count++;
    if (raw_input) {
        strncpy(state.last_impasse_input, raw_input, sizeof(state.last_impasse_input) - 1);
        state.last_impasse_input[sizeof(state.last_impasse_input) - 1] = '\0';
    }
}

int metacognition_impasse_count(void) {
    return (int)state.impasse_count;
}

void metacognition_record_conflict(const char* subject, const char* predicate) {
    state.conflict_count++;
    if (subject) {
        strncpy(state.last_conflict_subject, subject, sizeof(state.last_conflict_subject) - 1);
        state.last_conflict_subject[sizeof(state.last_conflict_subject) - 1] = '\0';
    }
    if (predicate) {
        strncpy(state.last_conflict_predicate, predicate, sizeof(state.last_conflict_predicate) - 1);
        state.last_conflict_predicate[sizeof(state.last_conflict_predicate) - 1] = '\0';
    }
}

MetacognitionState* metacognition_module_state(void) {
    return &state;
}

Module* metacognition_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "metacognition", &state, metacognition_init, metacognition_run, metacognition_cleanup);
    }
    return &m;
}
