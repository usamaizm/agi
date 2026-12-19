#ifndef BACKUP_H
#define BACKUP_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Writes the metadata backup exactly once, only with a
 * declared version; the count and last_backup move only
 * after the file is written and closed successfully.
 * Ticking and cleanup create nothing. */
void backup_create(BackupState* b);
/* No restorable snapshot exists, so restore is refused
 * (-1) instead of claiming a restore that did not happen. */
int backup_restore(BackupState* b, int version);

/* Binary MSG_NOTIFY payload for backup_handle_message:
 * producer-reported backup state, recorded exactly. */
typedef struct {
    char current_version[32]; /* nonempty, zero-padded */
    int32_t backup_count;     /* >= 0 */
    int32_t backup_interval;  /* >= 0; 0 = unreported */
    int32_t restore_enabled;  /* exactly 0 or 1 */
    int64_t last_backup;      /* >= 0; 0 when backup_count is 0 */
} BackupReportMsg;

/* Real handler (dummy-handler tranche 17): MSG_NOTIFY
 * BackupReportMsg records the producer-reported backup
 * state exactly and creates nothing. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int backup_handle_message(const Message* msg);

BackupState* backup_module_state(void);
Module* backup_module(void);

#endif
