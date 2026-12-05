#include "noreturn.h"
#include <string.h>
#include <stdarg.h>
#include "context.h"

static void record_reason(NoreturnState* ns, const char* reason) {
    if (!ns || !reason) return;
    ns->called_count++;
    strncpy(ns->last_reason, reason, sizeof(ns->last_reason) - 1);
    ns->last_reason[sizeof(ns->last_reason) - 1] = '\0';
}

void noreturn_init(void* state) {
    NoreturnState* ns = (NoreturnState*)state;
    ns->called_count = 0;
    ns->last_reason[0] = '\0';
}

void noreturn_run(void* state) {
    NoreturnState* ns = (NoreturnState*)state;
    if (!ns) return;
    if (ns->called_count > 0) {
        context_add_penalty(0.2f, 0);
    }
}

void noreturn_cleanup(void* state) {
    (void)state;
}

NORETURN_ATTR void noreturn_abort(const char* reason) {
    fprintf(stderr, "ABORT: %s\n", reason);
    abort();
}

NORETURN_ATTR void noreturn_shutdown(const char* reason) {
    fprintf(stderr, "SHUTDOWN: %s\n", reason);
    exit(0);
}

NORETURN_ATTR void noreturn_panic(const char* file, int line, const char* msg) {
    fprintf(stderr, "PANIC: %s:%d: %s\n", file, line, msg);
    abort();
}

void noreturn_fatal(NoreturnState* ns, const char* msg) {
    record_reason(ns, msg);
    fprintf(stderr, "FATAL: %s\n", msg);
    abort();
}

static NoreturnState state = {0};

NoreturnState* noreturn_module_state(void) {
    return &state;
}

Module* noreturn_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "noreturn", &state, noreturn_init, noreturn_run, noreturn_cleanup);
    }
    return &m;
}
