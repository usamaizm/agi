#include "backup.h"
#include "memory_safety.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define BACKUP_FILE "agi_backup.dat"

static BackupState backup_state = {0};

/* Nonempty text filling the field, zero-padded past the NUL. */
static int backup_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

void backup_init(void* state) {
    BackupState* b = (BackupState*)state;
    /* No version, interval, restore claim, or last-backup
     * time is invented; unreported state is zero. */
    if (b) memset(b, 0, sizeof(*b));
}

void backup_create(BackupState* b) {
    if (!b || b->current_version[0] == '\0' ||
        !memchr(b->current_version, '\0',
                sizeof(b->current_version)) ||
        b->backup_count < 0 || b->backup_count == INT_MAX) {
        return;
    }
    FILE* f = fopen(BACKUP_FILE, "w");
    if (!f) return;
    time_t now = time(NULL);
    int ok = fprintf(f, "VERSION: %s\n", b->current_version) >= 0 &&
             fprintf(f, "TIMESTAMP: %" PRIdMAX "\n",
                     (intmax_t)now) >= 0 &&
             fprintf(f, "BACKUP_COUNT: %d\n", b->backup_count) >= 0 &&
             fprintf(f, "TICK: %d\n", agi_context()->tick) >= 0;
    if (fclose(f) != 0) ok = 0;
    if (!ok) return;
    b->backup_count++;
    b->last_backup = now;
}

int backup_restore(BackupState* b, int version) {
    /* The metadata file is not a restorable snapshot, and
     * no restore implementation exists; refuse instead of
     * claiming a restore that did not happen. */
    (void)b;
    (void)version;
    return -1;
}

int backup_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(BackupReportMsg)) {
        return -1;
    }
    BackupReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!backup_padded_field(payload.current_version,
                             sizeof(payload.current_version)) ||
        payload.backup_count < 0 || payload.backup_interval < 0 ||
        (payload.restore_enabled != 0 &&
         payload.restore_enabled != 1) ||
        payload.last_backup < 0 ||
        (payload.backup_count == 0 && payload.last_backup != 0)) {
        return -1;
    }
    safe_strcpy(backup_state.current_version, payload.current_version,
                sizeof(backup_state.current_version));
    backup_state.backup_count = (int)payload.backup_count;
    backup_state.backup_interval = (int)payload.backup_interval;
    backup_state.restore_enabled = (int)payload.restore_enabled;
    backup_state.last_backup = (time_t)payload.last_backup;
    return 0;
}

void backup_run(void* state) {
    /* Ticking creates no backup; creation is explicit. */
    (void)state;
}

void backup_cleanup(void* state) {
    /* Cleanup creates no backup either. */
    BackupState* b = (BackupState*)state;
    if (b) memset(b, 0, sizeof(*b));
}

BackupState* backup_module_state(void) {
    return &backup_state;
}

Module* backup_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "backup", &backup_state,
                      backup_init, backup_run, backup_cleanup);
    }
    return &m;
}
