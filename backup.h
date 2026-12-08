#ifndef BACKUP_H
#define BACKUP_H

#include "module.h"
#include <time.h>

#define MAX_BACKUP_VERSIONS 8

typedef struct {
    time_t last_backup;
    int backup_interval;
    int backup_count;
    char current_version[32];
    int restore_enabled;
} BackupState;

void backup_init(void* state);
void backup_run(void* state);
void backup_cleanup(void* state);

void backup_create(BackupState* b);
int backup_restore(BackupState* b, int version);

BackupState* backup_module_state(void);
Module* backup_module(void);

#endif