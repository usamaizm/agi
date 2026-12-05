#include "translation_units.h"
#include <string.h>

static TranslationUnitsState state = {0};

void translation_units_init(void* state_ptr) {
    TranslationUnitsState* tus = (TranslationUnitsState*)state_ptr;
    if (!tus) return;
    memset(tus, 0, sizeof(TranslationUnitsState));
}

void translation_units_run(void* state_ptr) {
    TranslationUnitsState* tus = (TranslationUnitsState*)state_ptr;
    if (!tus) return;
    tus->compiled_count = 0;
    for (int i = 0; i < tus->translation_unit_count; i++) {
        if (tus->entries[i].compiled) tus->compiled_count++;
    }
}

void translation_units_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int translation_units_add(TranslationUnitsState* tus, const TranslationUnitDescriptor* descriptor) {
    if (!tus || !descriptor || tus->translation_unit_count >= TRANSLATION_UNITS_MAX) return -1;
    for (int i = 0; i < tus->translation_unit_count; i++) {
        if (strcmp(tus->entries[i].source_path, descriptor->source_path) == 0) {
            tus->entries[i] = *descriptor;
            return i;
        }
    }
    tus->entries[tus->translation_unit_count] = *descriptor;
    return tus->translation_unit_count++;
}

const TranslationUnitDescriptor* translation_units_find(TranslationUnitsState* tus, const char* source_path) {
    if (!tus || !source_path) return NULL;
    for (int i = 0; i < tus->translation_unit_count; i++) {
        if (strcmp(tus->entries[i].source_path, source_path) == 0) return &tus->entries[i];
    }
    return NULL;
}

int translation_units_count(TranslationUnitsState* tus) {
    return tus ? tus->translation_unit_count : 0;
}

TranslationUnitsState* translation_units_module_state(void) {
    return &state;
}

Module* translation_units_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "translation_units", &state, translation_units_init, translation_units_run, translation_units_cleanup);
    }
    return &m;
}
