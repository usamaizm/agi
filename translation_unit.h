#ifndef TRANSLATION_UNIT_H
#define TRANSLATION_UNIT_H

#include "module.h"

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

void translation_unit_define(TranslationUnitState* tu, const char* source_path);
void translation_unit_set_counts(TranslationUnitState* tu, int include_count, int symbol_count);
void translation_unit_set_compiled(TranslationUnitState* tu, int compiled);
const TranslationUnitDescriptor* translation_unit_descriptor(TranslationUnitState* tu);

TranslationUnitState* translation_unit_module_state(void);
Module* translation_unit_module(void);

#endif
