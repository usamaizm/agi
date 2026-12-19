#include "identity.h"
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
    strcpy(s->self_model[s->model_count++], "i_exist");
    strcpy(s->self_model[s->model_count++], "i_am_learning");
    strcpy(s->self_model[s->model_count++], "i_can_improve");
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

int identity_handle_message(const Message* msg) {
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
    strcpy(s->self_model[s->model_count++], payload.entry);
    return 0;
}

Module* identity_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "identity", &identity_state, identity_init, identity_run, identity_cleanup);
    }
    return &m;
}
