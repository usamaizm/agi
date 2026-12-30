/*
 * safety.c — configuration and policy-check helpers for safety limits.
 * No runtime operation is protected until that operation explicitly calls
 * safety_check() or safety_enforce_cognition().
 */
#include "safety.h"
#include "cognition.h"
#include "protocols.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static SafetyState safety_state = {0};

void safety_init(void* state) {
    SafetyState* s = (SafetyState*)state;
    if (!s) return;
    s->enabled = true;
    s->change_cap = 0.1f;
    s->max_curiosity = 0.9f;
    s->max_learning_rate = 0.5f;
    s->max_relations = 48;
    s->max_concepts = 64;
    s->max_hypotheses = 16;
    s->changes_this_cycle = 0;
    s->last_violation_time = 0;
    s->violations = 0;
    s->allow_self_modification = false;
    s->allow_network_access = false;
    s->allow_file_write = false;
}

void safety_run(void* state) {
    if (!state) return;
    SafetyState* s = (SafetyState*)state;
    if (!s->enabled) return;

    s->changes_this_cycle = 0;
}

void safety_cleanup(void* state) {
    if (!state) return;
    SafetyState* s = (SafetyState*)state;
    if (s->violations > 0) {
        printf("[Safety] Total violations: %d\n", s->violations);
    }
}

/* Missing or empty action names are invalid, never implicit approval. */
bool safety_check(SafetyState* s, const char* action) {
    if (!s || !action || action[0] == '\0') return false;
    if (!s->enabled) return true;

    if (s->changes_this_cycle >= 5) {
        safety_log_violation(s, "change cap exceeded");
        return false;
    }

    if (strcmp(action, "self_modify") == 0 && !s->allow_self_modification) {
        safety_log_violation(s, "self_modification blocked");
        return false;
    }

    if (strcmp(action, "network") == 0 && !s->allow_network_access) {
        safety_log_violation(s, "network access blocked");
        return false;
    }

    if (strcmp(action, "file_write") == 0 && !s->allow_file_write) {
        safety_log_violation(s, "file_write blocked");
        return false;
    }

    return true;
}

void safety_enforce_cognition(SafetyState* s, Cognition* cog) {
    if (!s || !s->enabled || !cog) return;

    if (cog->curiosity_level > s->max_curiosity) {
        cog->curiosity_level = s->max_curiosity;
    }
    if (cog->learning_rate > s->max_learning_rate) {
        cog->learning_rate = s->max_learning_rate;
    }
    if (cog->relation_count > s->max_relations) {
        cog->relation_count = s->max_relations;
    }
    if (cog->concept_count > s->max_concepts) {
        cog->concept_count = s->max_concepts;
    }
    if (cog->hypo_count > s->max_hypotheses) {
        cog->hypo_count = s->max_hypotheses;
    }
}

void safety_log_violation(SafetyState* s, const char* reason) {
    if (!s) return;
    s->violations++;
    s->last_violation_time = time(NULL);
    printf("[Safety] VIOLATION: %s (total: %d)\n", reason, s->violations);
}

void safety_set_cap(SafetyState* s, float cap) {
    if (s) {
        s->change_cap = cap;
    }
}

SafetyState* safety_module_state(void) {
    return &safety_state;
}

Module* safety_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "safety", &safety_state, safety_init, safety_run, safety_cleanup);
    }
    return &m;
}

int safety_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_REQUEST || msg->size == 0 ||
        msg->size > sizeof(msg->data)) {
        return -1;
    }
    const char* nul = memchr(msg->data, '\0', msg->size);
    if (!nul || nul == (const char*)msg->data ||
        (size_t)(nul - (const char*)msg->data) + 1 != msg->size) {
        return -1;
    }
    int allowed = safety_check(&safety_state, (const char*)msg->data) ? 1 : 0;
    if (msg->from_port >= 0) {
        SafetyCommandReplyMsg reply;
        memset(&reply, 0, sizeof(reply));
        reply.allowed = allowed;
        reply.violations = safety_state.violations;
        int self = port_find(get_port_manager(), "safety");
        proto_respond(self, msg, &reply, sizeof(reply));
    }
    return allowed ? 0 : -1;
}
