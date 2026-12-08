#include "scope.h"
#include <stdio.h>

void scope_init(void* state) {
    ScopeState* ss = (ScopeState*)state;
    ss->cleanup_count = 0;
    ss->last_scope_id = 0;
    ss->error_count = 0;
}

void scope_run(void* state) {
    ScopeState* ss = (ScopeState*)state;

#ifdef __GNUC__
    int id = scope_enter(ss);
    SCOPE_EXIT(scope_free) char* buf = (char*)malloc(100);
    if (buf) {
        printf("[scope] scope %d: allocated and will auto-free\n", id);
    }
    scope_exit(ss);
    printf("[scope] cleanup_count=%d, last_scope_id=%d\n", scope_get_count(ss), id);
#else
    (void)ss;
    printf("[scope] SCOPE_EXIT not supported on this compiler\n");
#endif
}

void scope_cleanup(void* state) {
    (void)state;
}

int scope_enter(ScopeState* ss) {
    if (!ss) return -1;
    ss->last_scope_id++;
    return ss->last_scope_id;
}

void scope_exit(ScopeState* ss) {
    if (!ss) return;
    ss->cleanup_count++;
}

int scope_get_count(ScopeState* ss) {
    return ss ? ss->cleanup_count : 0;
}

static ScopeState scope_state = {0};

ScopeState* scope_module_state(void) {
    return &scope_state;
}

Module* scope_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "scope", &scope_state, scope_init, scope_run, scope_cleanup);
    }
    return &m;
}
