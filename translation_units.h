#ifndef TRANSLATION_UNITS_H
#define TRANSLATION_UNITS_H

#include "translation_unit.h"

#define TRANSLATION_UNITS_MAX 512

typedef struct {
    TranslationUnitDescriptor entries[TRANSLATION_UNITS_MAX];
    int translation_unit_count;
    int compiled_count;
} TranslationUnitsState;

void translation_units_init(void* state);
void translation_units_run(void* state);
void translation_units_cleanup(void* state);

/* Appends exactly: an invalid descriptor, a duplicate
 * source path, and a full table reject (-1) instead of
 * silently replacing an entry; compiled_count is exact
 * on append. */
int translation_units_add(TranslationUnitsState* tus, const TranslationUnitDescriptor* descriptor);
const TranslationUnitDescriptor* translation_units_find(TranslationUnitsState* tus, const char* source_path);
int translation_units_count(TranslationUnitsState* tus);

/* Real handler (dummy-handler tranche 19): MSG_NOTIFY
 * TranslationUnitReportMsg appends the producer-reported
 * descriptor exactly and compiles nothing. Unknown types
 * and malformed payloads reject (-1) with state untouched. */
int translation_units_handle_message(const Message* msg);

TranslationUnitsState* translation_units_module_state(void);
Module* translation_units_module(void);

#endif
