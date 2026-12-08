#ifndef CLEANUP_H
#define CLEANUP_H

#include "module.h"
#include <time.h>

#define MAX_CLEANUP_TASKS 24

typedef enum {
    CLEAN_NONE = 0,
    CLEAN_TEMP,
    CLEAN_CACHE,
    CLEAN_LOGS,
    CLEAN_BACKUP,
    CLEAN_FULL
} CleanupType;

typedef struct {
    char path[64];
    long size;
    time_t last_cleaned;
    int auto_clean;
} CleanupTarget;

typedef struct {
    CleanupTarget targets[MAX_CLEANUP_TASKS];
    int target_count;
    CleanupType last_type;
    long bytes_freed;
    int dry_run;
} CleanupState;

void cleanup_init(void* state);
void cleanup_run(void* state);
void cleanup_cleanup(void* state);

int cleanup_add_target(CleanupState* c, const char* path, int auto_clean);
int cleanup_execute(CleanupState* c, CleanupType type);
void cleanup_set_dry_run(CleanupState* c, int dry_run);

CleanupState* cleanup_module_state(void);
Module* cleanup_module(void);

#endif