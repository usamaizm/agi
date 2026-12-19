#include "scope.h"
#include <limits.h>
#include <string.h>

static ScopeState scope_state = {0};

static int scope_report_valid(const ScopeReportMsg* m) {
    return m->cleanup_count >= 0 &&
           m->last_scope_id >= 0 &&
           m->error_count >= 0 &&
           m->cleanup_count <= m->last_scope_id;
}

void scope_init(void* state) {
    if (state) memset(state, 0, sizeof(ScopeState));
}

void scope_run(void* state) {
    /* Ticking enters and exits no demo scope. */
    (void)state;
}

void scope_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(ScopeState));
}

int scope_enter(ScopeState* ss) {
    if (!ss || ss->last_scope_id < 0 ||
        ss->last_scope_id >= INT_MAX ||
        ss->cleanup_count < 0 ||
        ss->cleanup_count > ss->last_scope_id) {
        return -1;
    }
    ss->last_scope_id++;
    return ss->last_scope_id;
}

void scope_exit(ScopeState* ss) {
    if (!ss || ss->cleanup_count < 0 ||
        ss->last_scope_id < 0 || ss->error_count < 0) {
        return;
    }
    if (ss->cleanup_count < ss->last_scope_id) {
        ss->cleanup_count++;
    } else if (ss->error_count < INT_MAX) {
        /* No open scope: record the error, invent no
         * cleanup. */
        ss->error_count++;
    }
}

int scope_get_count(ScopeState* ss) {
    return ss ? ss->cleanup_count : -1;
}

int scope_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ScopeReportMsg)) {
        return -1;
    }
    ScopeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!scope_report_valid(&payload)) return -1;
    memset(&scope_state, 0, sizeof(scope_state));
    scope_state.cleanup_count = payload.cleanup_count;
    scope_state.last_scope_id = payload.last_scope_id;
    scope_state.error_count = payload.error_count;
    return 0;
}

ScopeState* scope_module_state(void) {
    return &scope_state;
}

Module* scope_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "scope", &scope_state,
                      scope_init, scope_run, scope_cleanup);
    }
    return &m;
}
