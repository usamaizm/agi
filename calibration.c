#include "calibration.h"
#include "protocols.h"
#include "memory_safety.h"
#include "clock.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static CalibrationState state = {0};

void calibration_init(void* state_ptr) {
    CalibrationState* s = (CalibrationState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(CalibrationState));
}

void calibration_run(void* state_ptr) {
    (void)state_ptr;   /* pure measurement: nothing periodic to do */
}

void calibration_cleanup(void* state_ptr) {
    calibration_init(state_ptr);
}

static agi_status append_record(long prediction_id, float confidence, int outcome,
                                const char* source_module, int persist) {
    if (!isfinite(confidence) || confidence < 0.0f ||
        confidence > 1.0f || (outcome != 0 && outcome != 1) ||
        !source_module || source_module[0] == '\0' ||
        strlen(source_module) >= CALIBRATION_SOURCE_MAX ||
        strchr(source_module, ' ') != NULL) {
        return AGI_REPORT(AGI_ERR_INVALID, "calibration_record: bad confidence/outcome/source");
    }
    if (state.count >= CALIBRATION_MAX_RECORDS) {
        state.dropped_full++;
        return AGI_REPORT(AGI_ERR_FULL, "calibration_record: ledger full");
    }
    /* Stage locally: a failed durable append must not become a
     * successful in-memory calibration observation. */
    CalibrationRecord pending;
    pending.prediction_id = prediction_id;
    pending.confidence = confidence;
    pending.outcome = outcome;
    safe_strcpy(pending.source, source_module, sizeof(pending.source));
    pending.recorded_ms = clock_now_ms();

    if (persist && state.persist_path[0] != '\0') {
        FILE* f = fopen(state.persist_path, "a");
        if (!f) return AGI_REPORT(AGI_ERR_IO, "calibration_record: cannot open persist file");
        int written = fprintf(f, "%ld %.6f %d %s\n", pending.prediction_id,
                              (double)pending.confidence, pending.outcome,
                              pending.source);
        int closed = fclose(f);
        if (written < 0 || closed != 0) {
            return AGI_REPORT(AGI_ERR_IO, "calibration_record: persist write failed");
        }
    }

    state.records[state.count++] = pending;
    return AGI_OK;
}

agi_status calibration_record(long prediction_id, float confidence, int outcome, const char* source_module) {
    return append_record(prediction_id, confidence, outcome, source_module, 1);
}

float calibration_brier(void) {
    if (state.count == 0) return -1.0f;
    double sum = 0.0;
    for (int i = 0; i < state.count; i++) {
        double d = (double)state.records[i].confidence - (double)state.records[i].outcome;
        sum += d * d;
    }
    return (float)(sum / state.count);
}

float calibration_brier_for(const char* source_module) {
    if (!source_module) return -1.0f;
    double sum = 0.0;
    long n = 0;
    for (int i = 0; i < state.count; i++) {
        if (strcmp(state.records[i].source, source_module) != 0) continue;
        double d = (double)state.records[i].confidence - (double)state.records[i].outcome;
        sum += d * d;
        n++;
    }
    return n == 0 ? -1.0f : (float)(sum / (double)n);
}

int calibration_reliability(float* bins_out, int bin_count) {
    if (!bins_out || bin_count <= 0) return 0;
    for (int b = 0; b < bin_count; b++) {
        double sum = 0.0;
        long n = 0;
        for (int i = 0; i < state.count; i++) {
            int idx = (int)(state.records[i].confidence * (float)bin_count);
            if (idx >= bin_count) idx = bin_count - 1;   /* confidence 1.0 lands in the last bin */
            if (idx != b) continue;
            sum += state.records[i].outcome;
            n++;
        }
        bins_out[b] = n == 0 ? -1.0f : (float)(sum / (double)n);
    }
    return bin_count;
}

long calibration_count(void) {
    return state.count;
}

long calibration_count_for(const char* source_module) {
    if (!source_module) return 0;
    long n = 0;
    for (int i = 0; i < state.count; i++) {
        if (strcmp(state.records[i].source, source_module) == 0) n++;
    }
    return n;
}

agi_status calibration_set_persist_path(const char* path) {
    if (!path) {
        state.persist_path[0] = '\0';
        return AGI_OK;
    }
    if (path[0] == '\0' ||
        strlen(path) >= sizeof(state.persist_path)) {
        return AGI_REPORT(AGI_ERR_INVALID, "calibration_set_persist_path: path too long");
    }
    strncpy(state.persist_path, path, sizeof(state.persist_path) - 1);
    state.persist_path[sizeof(state.persist_path) - 1] = '\0';
    return AGI_OK;
}

agi_status calibration_load(void) {
    if (state.persist_path[0] == '\0') {
        return AGI_REPORT(AGI_ERR_STATE, "calibration_load: no persist path set");
    }
    FILE* f = fopen(state.persist_path, "r");
    if (!f) return AGI_REPORT(AGI_ERR_IO, "calibration_load: cannot open persist file");
    char line[256];
    agi_status result = AGI_OK;
    while (fgets(line, sizeof(line), f)) {
        long id;
        float conf;
        int outcome;
        char source[64];
        if (sscanf(line, "%ld %f %d %63s", &id, &conf, &outcome, source) != 4) {
            result = AGI_REPORT(AGI_ERR_IO, "calibration_load: malformed line");
            break;
        }
        result = append_record(id, conf, outcome, source, 0);
        if (result != AGI_OK) break;
    }
    fclose(f);
    return result;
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

static void calibration_cmd_reply(const Message* msg, const CalibrationCommandReplyMsg* reply) {
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "calibration");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
}

static int calibration_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(CalibrationCommandMsg))
        return -1;
    CalibrationCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.source, sizeof(cmd.source), 1)) return -1;
    CalibrationCommandReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.command = cmd.command;
    int rc = -1;
    if (cmd.command == CALIBRATION_COMMAND_RECORD) {
        if ((cmd.outcome != 0 && cmd.outcome != 1) ||
            !isfinite(cmd.confidence) || cmd.confidence < 0.0f ||
            cmd.confidence > 1.0f) return -1;
        rc = calibration_record(cmd.prediction_id, cmd.confidence,
                                cmd.outcome, cmd.source) == AGI_OK ? 0 : -1;
    } else if (cmd.command == CALIBRATION_COMMAND_QUERY_BRIER) {
        if (cmd.outcome != 0 || cmd.prediction_id != 0 ||
            cmd.confidence != 0.0f) return -1;
        rc = 0;
    } else {
        return -1;
    }
    reply.value = cmd.source[0] ? calibration_count_for(cmd.source)
                                 : calibration_count();
    reply.value_f = cmd.source[0] ? calibration_brier_for(cmd.source)
                                   : calibration_brier();
    reply.result = reply.value > 0 ? 1 : 0;
    calibration_cmd_reply(msg, &reply);
    return rc;
}

int calibration_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return calibration_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CalibrationReportMsg)) {
        return -1;
    }
    CalibrationReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (state.count < 0 || state.count > CALIBRATION_MAX_RECORDS ||
        state.dropped_full < 0 ||
        payload.count != (int64_t)state.count ||
        payload.dropped_full != (int64_t)state.dropped_full ||
        payload.brier != calibration_brier() ||
        (payload.persist_enabled != 0 &&
         payload.persist_enabled != 1) ||
        payload.persist_enabled !=
            (state.persist_path[0] != '\0' ? 1 : 0)) {
        return -1;
    }
    return 0;
}

CalibrationState* calibration_module_state(void) {
    return &state;
}

Module* calibration_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "calibration", &state, calibration_init, calibration_run, calibration_cleanup);
    }
    return &m;
}
