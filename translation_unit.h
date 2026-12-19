#ifndef TRANSLATION_UNIT_H
#define TRANSLATION_UNIT_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define TRANSLATION_UNIT_PATH_MAX 160

typedef struct {
    char source_path[TRANSLATION_UNIT_PATH_MAX];
    int include_count;
    int symbol_count;
    int compiled;
} TranslationUnitDescriptor;

typedef struct {
    TranslationUnitDescriptor current;
    int initialized;
} TranslationUnitState;

void translation_unit_init(void* state);
void translation_unit_run(void* state);
void translation_unit_cleanup(void* state);

/* Records exactly: an empty/over-long path is a no-op
 * (never truncated into a collision), and counts and the
 * compiled flag reset instead of carrying over stale. */
void translation_unit_define(TranslationUnitState* tu, const char* source_path);
/* Exact counts on a defined unit; negative counts and an
 * undefined unit are a no-op. */
void translation_unit_set_counts(TranslationUnitState* tu, int include_count, int symbol_count);
/* Exactly 0/1 on a defined unit; anything else is a no-op.
 * Compilation is the producer's assertion only. */
void translation_unit_set_compiled(TranslationUnitState* tu, int compiled);
const TranslationUnitDescriptor* translation_unit_descriptor(TranslationUnitState* tu);

/* Binary MSG_NOTIFY payload for
 * translation_unit_handle_message and
 * translation_units_handle_message: one producer-reported
 * translation unit descriptor, recorded exactly. */
typedef struct {
    char source_path[TRANSLATION_UNIT_PATH_MAX]; /* nonempty, zero-padded */
    int32_t include_count;                       /* >= 0 */
    int32_t symbol_count;                        /* >= 0 */
    int32_t compiled;                            /* exactly 0/1 */
} TranslationUnitReportMsg;

/* Real handler (dummy-handler tranche 19): MSG_NOTIFY
 * TranslationUnitReportMsg records the producer-reported
 * descriptor exactly and compiles nothing. Unknown types
 * and malformed payloads reject (-1) with state untouched. */
int translation_unit_handle_message(const Message* msg);

TranslationUnitState* translation_unit_module_state(void);
Module* translation_unit_module(void);

#endif
