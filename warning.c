#include "warning.h"
#include <string.h>
#include <time.h>

static WarningState state = {0};

void warning_init(void* st) {
    WarningState* w = (WarningState*)st;
    memset(w, 0, sizeof(WarningState));
    w->current.message[0] = '\0';
    w->warning_level = 0;
    w->last_warning = time(NULL);
}

void warning_run(void* st) {
    WarningState* w = (WarningState*)st;
    if (w->has_warning && time(NULL) - w->last_warning > 30) {
        w->has_warning = 0;
        w->warning_level = 0;
        w->current.message[0] = '\0';
    }
}

void warning_cleanup(void* st) {
    (void)st;
}

int warning_issue(WarningState* w, const char* message, int level) {
    if (!w || !message) return -1;
    strncpy(w->current.message, message, MAX_WARNING_LEN - 1);
    w->current.message[MAX_WARNING_LEN - 1] = '\0';
    w->current.level = level;
    w->current.issued = time(NULL);
    w->has_warning = 1;
    w->warning_level = level;
    w->last_warning = time(NULL);
    w->warnings_issued++;
    return 0;
}

void warning_clear(WarningState* w) {
    if (!w) return;
    w->has_warning = 0;
    w->warning_level = 0;
    w->current.message[0] = '\0';
}

int warning_get_level(WarningState* w) {
    return w ? w->warning_level : 0;
}

const char* warning_get_message(WarningState* w) {
    if (!w || !w->has_warning) return NULL;
    return w->current.message;
}

WarningState* warning_module_state(void) {
    return &state;
}

Module* warning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "warning", &state, warning_init, warning_run, warning_cleanup);
    }
    return &m;
}
