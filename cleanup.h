#ifndef CLEANUP_H
#define CLEANUP_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Records a target exactly; cleans nothing. Path nonempty and
 * unique, auto_clean exactly 0 or 1. */
int cleanup_add_target(CleanupState* c, const char* path, int auto_clean);
/* Returns -1 until a real cleanup adapter is configured;
 * never claims bytes freed that were not freed. */
int cleanup_execute(CleanupState* c, CleanupType type);
/* dry_run must be exactly 0 or 1; other values are ignored. */
void cleanup_set_dry_run(CleanupState* c, int dry_run);

/* Binary MSG_NOTIFY payload: one producer-reported target,
 * appended exactly; nothing is cleaned by message. path
 * nonempty zero-padded, size >= 0 and last_cleaned >= 0 as
 * reported (0 = unreported), auto_clean exactly 0 or 1. A
 * duplicate path rejects. last_type/bytes_freed/dry_run are
 * untouched. */
typedef struct {
    char path[64];        /* zero-padded */
    int64_t size;         /* >= 0 */
    int64_t last_cleaned; /* >= 0 */
    int32_t auto_clean;   /* exactly 0 or 1 */
} CleanupReportMsg;

/* Real handler (dummy-handler tranche 31): MSG_NOTIFY
 * CleanupReportMsg appends the producer-reported target
 * exactly. Unknown types and malformed payloads reject (-1)
 * with state untouched. */
int cleanup_handle_message(const Message* msg);

CleanupState* cleanup_module_state(void);
Module* cleanup_module(void);

#endif
