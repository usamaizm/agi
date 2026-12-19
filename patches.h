#ifndef PATCHES_H
#define PATCHES_H

#include "patch.h"

#define PATCHES_MAX 256

typedef struct {
    PatchDescriptor entries[PATCHES_MAX];
    int patch_count;
    int applied_count;
    int next_id;
} PatchesState;

void patches_init(void* state);
void patches_run(void* state);
void patches_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * id, and a full table reject (-1) instead of inventing
 * an id or silently replacing an entry; applied_count
 * is exact on append and next_id stays ahead of every
 * recorded id. */
int patches_add(PatchesState* ps, const PatchDescriptor* descriptor);
/* Exactly 0/1 on a recorded patch; an unknown id or a
 * non-0/1 flag rejects (-1), never coerced, and
 * applied_count stays exact. */
int patches_set_applied(PatchesState* ps, int id, int applied);
int patches_count(PatchesState* ps);

/* Real handler (dummy-handler tranche 24): MSG_NOTIFY
 * PatchReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int patches_handle_message(const Message* msg);

PatchesState* patches_module_state(void);
Module* patches_module(void);

#endif
