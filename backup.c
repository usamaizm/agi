#include "backup.h"
#include "knowledge.h"
#include "ai.h"
#include "brain.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BACKUP_FILE "agi_backup.dat"

static BackupState backup_state = {0};

void backup_init(void* state) {
    BackupState* b = (BackupState*)state;
    b->last_backup = time(NULL);
    b->backup_interval = 60; 
    b->backup_count = 0;
    strcpy(b->current_version, "0.1.0");
    b->restore_enabled = 1;
}

void backup_create(BackupState* b) {
    if (!b) return;
    
    FILE* f = fopen(BACKUP_FILE, "w");
    if (!f) return;
    
    fprintf(f, "VERSION: %s\n", b->current_version);
    fprintf(f, "TIMESTAMP: %" PRIdMAX "\n", (intmax_t)time(NULL));
    fprintf(f, "BACKUP_COUNT: %d\n", b->backup_count);
    fprintf(f, "TICK: %d\n", agi_context()->tick);
    
    
    
    
    fclose(f);
    b->backup_count++;
    b->last_backup = time(NULL);
    
    printf("[Backup] Created backup #%d\n", b->backup_count);
}

int backup_restore(BackupState* b, int version) {
    if (!b || !b->restore_enabled || version < 0 || version >= b->backup_count) {
        return -1;
    }
    
    
    
    printf("[Backup] Restore to version %d\n", version);
    return 0;
}

void backup_run(void* state) {
    BackupState* b = (BackupState*)state;
    SystemContext* ctx = agi_context();
    if (!b || !ctx) return;

    KnowledgeState* k = knowledge_module_state();

    time_t now = time(NULL);

    
    if (now - b->last_backup >= b->backup_interval) {
        backup_create(b);
    }

    
    if (k && k->fact_count > 0 && k->fact_count % 50 == 0) {
        backup_create(b);
    }

    
    if (b->backup_count > 0 && b->backup_count % 5 == 0) {
        emit_action(ctx, 1, 0.2f, 3); 
    }
}

void backup_cleanup(void* state) {
    BackupState* b = (BackupState*)state;
    if (b) {
        printf("[Backup] Total backups: %d\n", b->backup_count);
        
        backup_create(b);
    }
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