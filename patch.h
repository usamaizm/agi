#ifndef PATCH_H
#define PATCH_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define PATCH_TEXT_MAX 160
/* Message text fields are bounded so the payload fits
 * MAX_MESSAGE_SIZE; longer text remains recordable via
 * the explicit API. */
#define PATCH_MSG_TEXT_MAX 112

typedef struct {
    int id;
    char target_file[PATCH_TEXT_MAX];
    char summary[PATCH_TEXT_MAX];
    int line_start;
    int line_end;
    int applied;
} PatchDescriptor;

typedef struct {
    PatchDescriptor current;
    int initialized;
} PatchState;

void patch_init(void* state);
void patch_run(void* state);
void patch_cleanup(void* state);

/* Records exactly: a non-positive id, an empty/over-long
 * target file, or an over-long summary is a no-op (never
 * truncated into a collision); an empty summary is
 * unreported. Line range and applied reset instead of
 * carrying over stale: defining a patch does not apply
 * it. */
void patch_define(PatchState* ps, int id, const char* target_file, const char* summary);
/* 0/0 (unreported) or 1 <= line_start <= line_end, on a
 * defined patch only; anything else is a no-op. */
void patch_set_lines(PatchState* ps, int line_start, int line_end);
/* Exactly 0/1 on a defined patch; never coerced. */
void patch_set_applied(PatchState* ps, int applied);
const PatchDescriptor* patch_descriptor(PatchState* ps);

/* Binary MSG_NOTIFY payload for patch_handle_message
 * and patches_handle_message: one producer-reported
 * patch descriptor, recorded exactly; application is
 * the producer's assertion only. */
typedef struct {
    int32_t id;                               /* > 0 */
    char target_file[PATCH_MSG_TEXT_MAX];     /* nonempty, zero-padded */
    char summary[PATCH_MSG_TEXT_MAX];         /* may be empty, zero-padded */
    int32_t line_start;                       /* 0/0 or 1 <= start <= end */
    int32_t line_end;
    int32_t applied;                          /* exactly 0/1 */
} PatchReportMsg;

/* Real handler (dummy-handler tranche 24): MSG_NOTIFY
 * PatchReportMsg records the producer-reported
 * descriptor exactly and applies nothing. Unknown types
 * and malformed payloads reject (-1) with state
 * untouched. */
int patch_handle_message(const Message* msg);

PatchState* patch_module_state(void);
Module* patch_module(void);

#endif
