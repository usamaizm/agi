#include "translation_unit.h"
#include <string.h>
#include "context.h"

static TranslationUnitState state = {0};

void translation_unit_init(void* state_ptr) {
    TranslationUnitState* tu = (TranslationUnitState*)state_ptr;
    if (!tu) return;
    memset(tu, 0, sizeof(TranslationUnitState));
}

void translation_unit_run(void* state_ptr) {
    TranslationUnitState* tu = (TranslationUnitState*)state_ptr;
    if (!tu) return;
    if (tu->initialized && tu->current.compiled) {
        context_add_reward(0.1f, 0);
    }
}

void translation_unit_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void translation_unit_define(TranslationUnitState* tu, const char* source_path) {
    if (!tu || !source_path) return;
    strncpy(tu->current.source_path, source_path, sizeof(tu->current.source_path) - 1);
    tu->current.source_path[sizeof(tu->current.source_path) - 1] = '\0';
    tu->initialized = 1;
}

void translation_unit_set_counts(TranslationUnitState* tu, int include_count, int symbol_count) {
    if (!tu) return;
    tu->current.include_count = include_count;
    tu->current.symbol_count = symbol_count;
}

void translation_unit_set_compiled(TranslationUnitState* tu, int compiled) {
    if (!tu) return;
    tu->current.compiled = compiled ? 1 : 0;
}

const TranslationUnitDescriptor* translation_unit_descriptor(TranslationUnitState* tu) {
    if (!tu || !tu->initialized) return NULL;
    return &tu->current;
}

TranslationUnitState* translation_unit_module_state(void) {
    return &state;
}

Module* translation_unit_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "translation_unit", &state, translation_unit_init, translation_unit_run, translation_unit_cleanup);
    }
    return &m;
}
