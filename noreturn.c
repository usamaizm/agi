#include "noreturn.h"
#include "memory_safety.h"
#include <limits.h>
#include <string.h>

static NoreturnState noreturn_state = {0};

/* Reason NUL-terminated within the field and zero-padded
 * past the NUL; empty is allowed only when allow_empty. */
static int noreturn_padded_field(const char* field,
                                 size_t size,
                                 int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int noreturn_report_valid(const NoreturnReportMsg* m) {
    if (m->called_count < 0 ||
        !noreturn_padded_field(m->last_reason,
                               sizeof(m->last_reason), 1)) {
        return 0;
    }
    /* A recorded call carries its reason; no call
     * carries nothing. */
    return (m->called_count > 0) ==
           (m->last_reason[0] != '\0');
}

static void record_reason(NoreturnState* ns,
                          const char* reason) {
    if (!ns || !reason || reason[0] == '\0' ||
        strlen(reason) >= NORETURN_REASON_MAX ||
        ns->called_count < 0 ||
        ns->called_count >= INT_MAX) {
        return;
    }
    ns->called_count++;
    memset(ns->last_reason, 0, sizeof(ns->last_reason));
    safe_strcpy(ns->last_reason, reason, sizeof(ns->last_reason));
}

void noreturn_init(void* state) {
    if (state) memset(state, 0, sizeof(NoreturnState));
}

void noreturn_run(void* state) {
    /* Ticking aborts and shuts down nothing. */
    (void)state;
}

void noreturn_cleanup(void* state) {
    if (state) memset(state, 0, sizeof(NoreturnState));
}

NORETURN_ATTR void noreturn_abort(const char* reason) {
    fprintf(stderr, "ABORT: %s\n",
            reason ? reason : "(unreported)");
    abort();
}

NORETURN_ATTR void noreturn_shutdown(const char* reason) {
    fprintf(stderr, "SHUTDOWN: %s\n",
            reason ? reason : "(unreported)");
    exit(0);
}

NORETURN_ATTR void noreturn_panic(const char* file, int line,
                                  const char* msg) {
    fprintf(stderr, "PANIC: %s:%d: %s\n",
            file ? file : "(unreported)", line,
            msg ? msg : "(unreported)");
    abort();
}

void noreturn_fatal(NoreturnState* ns, const char* msg) {
    record_reason(ns, msg);
    fprintf(stderr, "FATAL: %s\n",
            msg ? msg : "(unreported)");
    abort();
}

int noreturn_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(NoreturnReportMsg)) {
        return -1;
    }
    NoreturnReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!noreturn_report_valid(&payload)) return -1;
    memset(&noreturn_state, 0, sizeof(noreturn_state));
    safe_strcpy(noreturn_state.last_reason, payload.last_reason,
                sizeof(noreturn_state.last_reason));
    noreturn_state.called_count = payload.called_count;
    return 0;
}

NoreturnState* noreturn_module_state(void) {
    return &noreturn_state;
}

Module* noreturn_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "noreturn", &noreturn_state,
                      noreturn_init, noreturn_run,
                      noreturn_cleanup);
    }
    return &m;
}
