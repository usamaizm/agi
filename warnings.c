/*
 * warnings.c — bounded warnings, exact. Levels and counts are
 * producer evidence: highest_level is maintained exactly on
 * push/acknowledge (never stale until a tick), over-long text
 * rejects instead of truncating, and a missing source records
 * as empty, never as a previous entry's source.
 */
#include "warnings.h"
#include <string.h>
#include <time.h>

static WarningsState state = {0};

void warnings_init(void* st) {
    WarningsState* w = (WarningsState*)st;
    if (!w) return;
    memset(w, 0, sizeof(WarningsState));
}

static void warnings_recompute_highest(WarningsState* w) {
    w->highest_level = 0;
    for (int i = 0; i < w->entry_count; i++) {
        if (!w->entries[i].acknowledged &&
            w->entries[i].level > w->highest_level) {
            w->highest_level = w->entries[i].level;
        }
    }
}

void warnings_run(void* st) {
    WarningsState* w = (WarningsState*)st;
    if (!w) return;
    warnings_recompute_highest(w);
}

void warnings_cleanup(void* st) {
    (void)st;
}

static int warnings_append(WarningsState* w, const char* message,
                           int level, const char* source,
                           time_t timestamp) {
    if (!w || !message || !message[0] ||
        strlen(message) >= MAX_WARN_MSG_LEN || level < 1 ||
        (source && strlen(source) >= 32) ||
        w->entry_count >= MAX_WARNINGS) {
        return -1;
    }
    int idx = w->entry_count;
    WarningEntry* e = &w->entries[idx];
    memset(e, 0, sizeof(WarningEntry));
    memcpy(e->message, message, strlen(message));
    if (source) memcpy(e->source, source, strlen(source));
    e->level = level;
    e->timestamp = timestamp;
    e->acknowledged = 0;
    w->entry_count++;
    w->active_warnings++;
    if (level > w->highest_level) w->highest_level = level;
    return idx;
}

int warnings_push(WarningsState* w, const char* message, int level, const char* source) {
    return warnings_append(w, message, level, source, time(NULL));
}

int warnings_acknowledge(WarningsState* w, int index) {
    if (!w || index < 0 || index >= w->entry_count) return -1;
    if (!w->entries[index].acknowledged) {
        w->entries[index].acknowledged = 1;
        w->active_warnings--;
        warnings_recompute_highest(w);
    }
    return 0;
}

void warnings_clear_all(WarningsState* w) {
    if (!w) return;
    for (int i = 0; i < w->entry_count; i++) {
        w->entries[i].acknowledged = 1;
    }
    w->active_warnings = 0;
    w->highest_level = 0;
}

int warnings_count(WarningsState* w) {
    return w ? w->entry_count : 0;
}

const WarningEntry* warnings_get(WarningsState* w, int index) {
    if (!w || index < 0 || index >= w->entry_count) return NULL;
    return &w->entries[index];
}

static int warnings_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int warnings_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WarningMsg)) {
        return -1;
    }
    WarningMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.level < 1 || payload.timestamp < 0 ||
        !warnings_padded_field(payload.message, sizeof(payload.message)) ||
        !warnings_padded_field(payload.source, sizeof(payload.source))) {
        return -1;
    }
    return warnings_append(&state, payload.message, payload.level,
                           payload.source,
                           (time_t)payload.timestamp) >= 0 ? 0 : -1;
}

WarningsState* warnings_module_state(void) {
    return &state;
}

Module* warnings_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "warnings", &state, warnings_init, warnings_run, warnings_cleanup);
    }
    return &m;
}
