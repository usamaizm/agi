#include "warnings.h"
#include <string.h>
#include <time.h>

static WarningsState state = {0};

void warnings_init(void* st) {
    WarningsState* w = (WarningsState*)st;
    memset(w, 0, sizeof(WarningsState));
    w->head = 0;
    w->highest_level = 0;
}

void warnings_run(void* st) {
    WarningsState* w = (WarningsState*)st;
    w->highest_level = 0;
    for (int i = 0; i < w->entry_count; i++) {
        if (!w->entries[i].acknowledged && w->entries[i].level > w->highest_level) {
            w->highest_level = w->entries[i].level;
        }
    }
}

void warnings_cleanup(void* st) {
    (void)st;
}

int warnings_push(WarningsState* w, const char* message, int level, const char* source) {
    if (!w || !message || w->entry_count >= MAX_WARNINGS) return -1;
    int idx = w->entry_count;
    strncpy(w->entries[idx].message, message, MAX_WARN_MSG_LEN - 1);
    w->entries[idx].message[MAX_WARN_MSG_LEN - 1] = '\0';
    w->entries[idx].level = level;
    if (source) {
        strncpy(w->entries[idx].source, source, 31);
        w->entries[idx].source[31] = '\0';
    }
    w->entries[idx].timestamp = time(NULL);
    w->entries[idx].acknowledged = 0;
    w->entry_count++;
    w->active_warnings++;
    if (level > w->highest_level) w->highest_level = level;
    return idx;
}

int warnings_acknowledge(WarningsState* w, int index) {
    if (!w || index < 0 || index >= w->entry_count) return -1;
    if (!w->entries[index].acknowledged) {
        w->entries[index].acknowledged = 1;
        w->active_warnings--;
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
