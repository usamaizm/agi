#include "identity.h"
#include "memory_safety.h"
#include "module.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

static int identity_field(const char* field, size_t size,
                          int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int identity_state_valid(const IdentityState* s) {
    if (!s || s->model_count < 0 ||
        s->model_count > MAX_SELF_MODEL ||
        !isfinite(s->reward_prob) || s->reward_prob < 0.0f ||
        s->reward_prob > 1.0f ||
        !isfinite(s->reward_amount) || s->reward_amount < 0.0f ||
        !isfinite(s->penalty_amount) || s->penalty_amount < 0.0f ||
        !isfinite(s->self_awareness) ||
        s->self_awareness < 0.0f || s->self_awareness > 1.0f ||
        s->last_reflection < 0) {
        return 0;
    }
    for (int i = 0; i < s->model_count; i++) {
        if (!identity_field(s->self_model[i],
                            sizeof(s->self_model[i]), 0)) {
            return 0;
        }
        for (int j = 0; j < i; j++) {
            if (strcmp(s->self_model[i], s->self_model[j]) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

void identity_init(void* state) {
    IdentityState* s = (IdentityState*)state;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->reward_prob = 0.7f;
    s->reward_amount = 1.0f;
    s->penalty_amount = 0.5f;
    s->last_reflection = time(NULL);
    s->self_awareness = 0.5f;
    safe_strcpy(s->self_model[s->model_count++], "i_exist", sizeof(s->self_model[0]));
    safe_strcpy(s->self_model[s->model_count++], "i_am_learning", sizeof(s->self_model[0]));
    safe_strcpy(s->self_model[s->model_count++], "i_can_improve", sizeof(s->self_model[0]));
}

void identity_reflect(IdentityState* s) {
    if (!identity_state_valid(s)) return;
    time_t now = time(NULL);
    if (now - s->last_reflection > 30) {
        s->last_reflection = now;
    }
}

void identity_run(void* state) {
    (void)state;
}

void identity_cleanup(void* state) {
    identity_init(state);
}

static IdentityState identity_state;

IdentityState* identity_module_state(void) {
    return &identity_state;
}

static int identity_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(IdentityCmdMsg))
        return -1;
    IdentityCmdMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != IDENTITY_CMD_MAGIC) return -1;
    IdentityState* s = &identity_state;
    if (!identity_state_valid(s)) return -1;
    if (cmd.op == IDENTITY_CMD_REFLECT) {
        if (!identity_field(cmd.entry, sizeof(cmd.entry), 1) ||
            cmd.entry[0] != '\0') return -1;
        identity_reflect(s);
        return identity_state_valid(s) ? 0 : -1;
    }
    if (!identity_field(cmd.entry, sizeof(cmd.entry), 0)) return -1;
    int present = 0;
    for (int i = 0; i < s->model_count; i++)
        if (strcmp(s->self_model[i], cmd.entry) == 0) present = 1;
    if (cmd.op == IDENTITY_CMD_QUERY_ENTRY) return present ? 0 : -1;
    if (cmd.op != IDENTITY_CMD_ADD_ENTRY || present ||
        s->model_count >= MAX_SELF_MODEL) return -1;
    safe_strcpy(s->self_model[s->model_count], cmd.entry,
                sizeof(s->self_model[0]));
    s->model_count++;
    return 0;
}

int identity_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return identity_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(IdentityReportMsg)) {
        return -1;
    }
    IdentityReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    IdentityState* s = &identity_state;
    if (!identity_state_valid(s) ||
        !identity_field(payload.entry, sizeof(payload.entry), 1) ||
        payload.reward_prob != s->reward_prob ||
        payload.reward_amount != s->reward_amount ||
        payload.penalty_amount != s->penalty_amount ||
        payload.self_awareness != s->self_awareness ||
        payload.last_reflection != (int64_t)s->last_reflection) {
        return -1;
    }
    if (payload.entry[0] == '\0') {
        return payload.model_count == s->model_count ? 0 : -1;
    }
    if (payload.model_count != s->model_count + 1 ||
        s->model_count >= MAX_SELF_MODEL) {
        return -1;
    }
    for (int i = 0; i < s->model_count; i++) {
        if (strcmp(s->self_model[i], payload.entry) == 0) {
            return -1;
        }
    }
    safe_strcpy(s->self_model[s->model_count++], payload.entry, sizeof(s->self_model[0]));
    return 0;
}

Module* identity_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "identity", &identity_state, identity_init, identity_run, identity_cleanup);
    }
    return &m;
}
