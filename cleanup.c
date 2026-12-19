#include "cleanup.h"

#include <limits.h>
#include <string.h>

static CleanupState cleanup_state;

static int cleanup_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int cleanup_find(CleanupState* c, const char* path) {
    if (!c || !path || c->target_count < 0 ||
        c->target_count > MAX_CLEANUP_TASKS) {
        return 0;
    }
    for (int i = 0; i < c->target_count; i++) {
        if (strcmp(c->targets[i].path, path) == 0) return 1;
    }
    return 0;
}

void cleanup_init(void* state) {
    CleanupState* c = (CleanupState*)state;
    if (!c) return;
    memset(c, 0, sizeof(CleanupState));
    c->last_type = CLEAN_NONE;
}

void cleanup_run(void* state) {
    /* Ticking cleans nothing, auto_clean or not. */
    (void)state;
}

void cleanup_cleanup(void* state) {
    cleanup_init(state);
}

int cleanup_add_target(CleanupState* c, const char* path, int auto_clean) {
    if (!c || !path || !path[0] || strlen(path) >= 64 ||
        (auto_clean != 0 && auto_clean != 1) ||
        c->target_count < 0 || c->target_count >= MAX_CLEANUP_TASKS ||
        cleanup_find(c, path)) {
        return -1; /* never truncates into a collision */
    }
    CleanupTarget* t = &c->targets[c->target_count++];
    memset(t, 0, sizeof(*t));
    memcpy(t->path, path, strlen(path) + 1);
    t->size = 0;
    t->last_cleaned = 0;
    t->auto_clean = auto_clean;
    return 0;
}

int cleanup_execute(CleanupState* c, CleanupType type) {
    (void)type;
    if (!c) return -1;
    /* No cleanup adapter exists: refuse rather than stamping
     * targets cleaned and claiming their sizes as freed. */
    return -1;
}

void cleanup_set_dry_run(CleanupState* c, int dry_run) {
    if (!c || (dry_run != 0 && dry_run != 1)) return;
    c->dry_run = dry_run;
}

int cleanup_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CleanupReportMsg)) {
        return -1;
    }
    CleanupReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!cleanup_padded(payload.path, sizeof(payload.path)) ||
        payload.size < 0 || payload.size > LONG_MAX ||
        payload.last_cleaned < 0 ||
        (payload.auto_clean != 0 && payload.auto_clean != 1) ||
        cleanup_state.target_count < 0 ||
        cleanup_state.target_count >= MAX_CLEANUP_TASKS ||
        cleanup_find(&cleanup_state, payload.path)) {
        return -1;
    }
    CleanupTarget* t =
        &cleanup_state.targets[cleanup_state.target_count++];
    memset(t, 0, sizeof(*t));
    memcpy(t->path, payload.path, sizeof(t->path));
    t->size = (long)payload.size;
    t->last_cleaned = (time_t)payload.last_cleaned;
    t->auto_clean = payload.auto_clean;
    return 0;
}

CleanupState* cleanup_module_state(void) {
    return &cleanup_state;
}

Module* cleanup_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "cleanup", &cleanup_state, cleanup_init,
                      cleanup_run, cleanup_cleanup);
    }
    return &m;
}
