#include "warning.h"
#include <limits.h>
#include <string.h>
#include <time.h>

static WarningState state = {0};

void warning_init(void* st) {
    WarningState* w = (WarningState*)st;
    if (w) memset(w, 0, sizeof(*w));
}

void warning_run(void* st) {
    /* No tick expiry: a warning stands until cleared. */
    (void)st;
}

void warning_cleanup(void* st) {
    WarningState* w = (WarningState*)st;
    if (w) memset(w, 0, sizeof(*w));
}

static int valid_message_text(const char* text, size_t cap) {
    size_t len = 0;
    while (len < cap && text[len]) {
        unsigned char c = (unsigned char)text[len];
        if (c < ' ' || c == 0x7f) return 0;
        len++;
    }
    if (len == 0 || len == cap) return 0;
    for (size_t i = len + 1; i < cap; i++)
        if (text[i]) return 0;
    return 1;
}

static int valid_message_cstr(const char* text) {
    if (!text || !text[0] || strlen(text) >= MAX_WARNING_LEN) return 0;
    for (const char* p = text; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < ' ' || c == 0x7f) return 0;
    }
    return 1;
}

static int valid_level(int level) {
    return level >= WARNING_LEVEL_LOW && level <= WARNING_LEVEL_CRITICAL;
}

static int record_warning(WarningState* w, const char* message,
                          int level, time_t issued) {
    if (w->has_warning || w->warnings_issued < 0 ||
        w->warnings_issued == INT_MAX) {
        return -1;
    }
    memset(&w->current, 0, sizeof(w->current));
    memcpy(w->current.message, message, strlen(message) + 1);
    w->current.level = level;
    w->current.issued = issued;
    w->has_warning = 1;
    w->warning_level = level;
    w->last_warning = issued;
    w->warnings_issued++;
    return 0;
}

int warning_issue(WarningState* w, const char* message, int level) {
    if (!w || !valid_message_cstr(message) || !valid_level(level)) {
        return -1;
    }
    return record_warning(w, message, level, time(NULL));
}

void warning_clear(WarningState* w) {
    if (!w) return;
    memset(&w->current, 0, sizeof(w->current));
    w->has_warning = 0;
    w->warning_level = 0;
    /* last_warning and warnings_issued are history; they stand. */
}

int warning_get_level(WarningState* w) {
    return w ? w->warning_level : 0;
}

const char* warning_get_message(WarningState* w) {
    if (!w || !w->has_warning) return NULL;
    return w->current.message;
}

int warning_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WarningIssueMsg)) {
        return -1;
    }
    WarningIssueMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!valid_message_text(payload.message, sizeof(payload.message)) ||
        !valid_level((int)payload.level) || payload.issued < 0) {
        return -1;
    }
    return record_warning(&state, payload.message, (int)payload.level,
                          (time_t)payload.issued);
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
