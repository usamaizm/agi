#include "metacognition.h"
#include "protocols.h"
#include "memory_safety.h"
#include "calibration.h"
#include "clock.h"
#include <math.h>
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
    metacognition_init(state_ptr);
}

void metacognition_observe_prediction(long prediction_id, float confidence, const char* source_module) {
    if (!isfinite(confidence) || confidence < 0.0f ||
        confidence > 1.0f ||
        (source_module &&
         strlen(source_module) >= METACOGNITION_SOURCE_MAX)) {
        return;
    }
    for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
        if (state.open[i].active &&
            state.open[i].prediction_id == prediction_id) {
            return;   /* duplicate open id: untouched */
        }
    }
    for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
        OpenPrediction* p = &state.open[i];
        if (p->active) continue;
        p->prediction_id = prediction_id;
        p->confidence = confidence;
        if (source_module) {
            safe_strcpy(p->source, source_module, sizeof(p->source));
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
    if (correct != 0 && correct != 1) return;
    for (int i = 0; i < METACOGNITION_MAX_OPEN; i++) {
        OpenPrediction* p = &state.open[i];
        if (!p->active || p->prediction_id != prediction_id) continue;
        /* Keep the prediction open when durable calibration fails so the
         * caller can retry; never report an outcome as consumed when its
         * measurement was not committed. */
        if (calibration_record(p->prediction_id, p->confidence, correct,
                               p->source) != AGI_OK) return;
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
    if (!isfinite(confidence)) {
        if (reason_out && reason_max > 0) {
            snprintf(reason_out, reason_max,
                     "confidence is not finite");
        }
        state.abstentions++;
        return true;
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
    if (!isfinite(threshold)) return;
    if (threshold < 0.0f) threshold = 0.0f;
    if (threshold > 1.0f) threshold = 1.0f;
    state.abstain_threshold = threshold;
}

void metacognition_record_impasse(const char* raw_input) {
    if (!raw_input || raw_input[0] == '\0' ||
        strlen(raw_input) >= sizeof(state.last_impasse_input)) {
        return;
    }
    state.impasse_count++;
    safe_strcpy(state.last_impasse_input, raw_input, sizeof(state.last_impasse_input));
}

int metacognition_impasse_count(void) {
    return (int)state.impasse_count;
}

void metacognition_record_conflict(const char* subject, const char* predicate) {
    if (!subject || subject[0] == '\0' ||
        strlen(subject) >= sizeof(state.last_conflict_subject) ||
        !predicate || predicate[0] == '\0' ||
        strlen(predicate) >= sizeof(state.last_conflict_predicate)) {
        return;
    }
    state.conflict_count++;
    safe_strcpy(state.last_conflict_subject, subject, sizeof(state.last_conflict_subject));
    safe_strcpy(state.last_conflict_predicate, predicate, sizeof(state.last_conflict_predicate));
}


/* Tranche 2 command helpers: padded fixed-size strings must be
 * NUL-terminated with zero padding (goal-handler precedent), and
 * replies ride MSG_RESPONSE echoing the correlation id. */
static int cmd_str_valid(const char* s, size_t cap, int allow_empty) {
    const char* end = (const char*)memchr(s, 0, cap);
    if (!end || (!allow_empty && end == s)) return 0;
    for (const char* p = end + 1; p < s + cap; ++p)
        if (*p != 0) return 0;
    return 1;
}

static void metacognition_cmd_reply(const Message* msg, const MetacognitionCommandReplyMsg* reply) {
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "metacognition");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
}

static int metacognition_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(MetacognitionCommandMsg))
        return -1;
    MetacognitionCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.source, sizeof(cmd.source), 1)) return -1;
    MetacognitionCommandReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.command = cmd.command;
    int rc = -1;
    switch ((MetacognitionCommand)cmd.command) {
        case METACOGNITION_COMMAND_OBSERVE_PREDICTION:
            if (cmd.correct != 0 || !isfinite(cmd.confidence) ||
                cmd.confidence < 0.0f || cmd.confidence > 1.0f ||
                metacognition_prediction_open(cmd.prediction_id))
                return -1;
            metacognition_observe_prediction(cmd.prediction_id,
                                             cmd.confidence, cmd.source);
            rc = metacognition_prediction_open(cmd.prediction_id) ? 0 : -1;
            reply.result = rc == 0 ? 1 : 0;
            break;
        case METACOGNITION_COMMAND_OBSERVE_OUTCOME:
            if (cmd.source[0] || cmd.confidence != 0.0f ||
                (cmd.correct != 0 && cmd.correct != 1)) return -1;
            reply.result =
                metacognition_prediction_open(cmd.prediction_id) ? 1 : 0;
            metacognition_observe_outcome(cmd.prediction_id, cmd.correct);
            rc = 0; /* orphan outcomes are counted, not fabricated */
            break;
        case METACOGNITION_COMMAND_SHOULD_ABSTAIN: {
            if (cmd.correct != 0 || cmd.prediction_id != 0 ||
                !isfinite(cmd.confidence) || cmd.confidence < 0.0f ||
                cmd.confidence > 1.0f) return -1;
            char reason[64] = {0};
            int abstain = metacognition_should_abstain(
                cmd.source[0] ? cmd.source : NULL, cmd.confidence,
                reason, sizeof(reason)) ? 1 : 0;
            reply.result = abstain;
            safe_strcpy(reply.text, reason, sizeof(reply.text));
            rc = 0;
            break;
        }
        default:
            return -1;
    }
    reply.value = state.open_count;
    metacognition_cmd_reply(msg, &reply);
    return rc;
}

int metacognition_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return metacognition_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MetacognitionReportMsg)) {
        return -1;
    }
    MetacognitionReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.open_count != (int64_t)state.open_count ||
        payload.predictions_observed !=
            (int64_t)state.predictions_observed ||
        payload.outcomes_observed !=
            (int64_t)state.outcomes_observed ||
        payload.orphan_outcomes !=
            (int64_t)state.orphan_outcomes ||
        payload.expired_predictions !=
            (int64_t)state.expired_predictions ||
        payload.dropped_predictions !=
            (int64_t)state.dropped_predictions ||
        payload.abstentions != (int64_t)state.abstentions ||
        payload.impasse_count != (int64_t)state.impasse_count ||
        payload.conflict_count != (int64_t)state.conflict_count ||
        payload.abstain_threshold != state.abstain_threshold ||
        payload.abstain_brier_limit != state.abstain_brier_limit ||
        payload.abstain_min_samples !=
            (int64_t)state.abstain_min_samples ||
        payload.prediction_timeout_ms !=
            state.prediction_timeout_ms) {
        return -1;
    }
    return 0;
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
