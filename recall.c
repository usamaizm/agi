#include "recall.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include <limits.h>
#include <string.h>
#include <time.h>

void recall_init(void* state) {
    RecallState* rs = (RecallState*)state;
    rs->memory_count = 0;
    rs->recall_accuracy = 0.0f;
    rs->retrieval_latency = 0.0f;
    rs->last_recall = 0.0f;
}

void recall_run(void* state) {
    RecallState* rs = (RecallState*)state;
    if (rs->memory_count > 0) {
        rs->retrieval_latency *= 0.99f;
        rs->recall_accuracy += (0.8f - rs->recall_accuracy) * 0.01f;
    }
}

void recall_cleanup(void* state) {
    (void)state;
}

float recall_find(RecallState* rs, const char* query) {
    if (!rs || !query) return 0.0f;
    (void)query;
    rs->last_recall = (float)time(NULL);
    float result = rs->recall_accuracy * 0.9f;
    if (rs->memory_count > 0) {
        result += 0.1f;
    }
    rs->retrieval_latency = 0.05f + (1.0f / (float)(rs->memory_count + 1)) * 0.1f;
    return result;
}

float recall_get_accuracy(RecallState* rs) {
    return rs ? rs->recall_accuracy : 0.0f;
}

void recall_log_attempt(RecallState* rs, int success) {
    if (!rs) return;
    rs->memory_count++;
    if (success) {
        rs->recall_accuracy += (1.0f - rs->recall_accuracy) * 0.1f;
    } else {
        rs->recall_accuracy *= 0.95f;
    }
}

static RecallState recall_state = {0};

RecallState* recall_module_state(void) {
    return &recall_state;
}

Module* recall_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "recall", &recall_state, recall_init, recall_run, recall_cleanup);
    }
    return &m;
}

int recall_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(RecallCmdMsg)) return -1;
        RecallCmdMsg cmd; memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != RECALL_CMD_MAGIC || msg->is_remote) return -1;
        int result = -1; double value_f = 0;
        if (cmd.op == RECALL_CMD_LOG) {
            if ((cmd.success == 0 || cmd.success == 1) &&
                recall_state.memory_count < INT_MAX) {
                recall_log_attempt(&recall_state, cmd.success);
                result = 0;
            }
        } else if (cmd.op == RECALL_CMD_ACCURACY) {
            result = recall_state.memory_count > 0 ? 0 : -1;
            if (result == 0) value_f = recall_get_accuracy(&recall_state);
        }
        proto_reply_module("recall", msg, cmd.op, result,
                           recall_state.memory_count, value_f, NULL);
        return result;
    }
    if (!msg || msg->type != MSG_NOTIFY) return -1;
    int success;
    if (msg->size == sizeof("success") &&
        memcmp(msg->data, "success", sizeof("success")) == 0) {
        success = 1;
    } else if (msg->size == sizeof("failure") &&
               memcmp(msg->data, "failure", sizeof("failure")) == 0) {
        success = 0;
    } else {
        return -1;
    }
    recall_log_attempt(&recall_state, success);
    return 0;
}
