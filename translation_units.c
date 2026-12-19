#include "translation_units.h"
#include <string.h>

static TranslationUnitsState state = {0};

/* Nonempty text NUL-terminated within the field,
 * zero-padded past the NUL. */
static int translation_units_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int translation_units_valid(const TranslationUnitDescriptor* d) {
    return d &&
           translation_units_field(d->source_path,
                                   sizeof(d->source_path)) &&
           d->include_count >= 0 && d->symbol_count >= 0 &&
           (d->compiled == 0 || d->compiled == 1);
}

static int translation_units_count_valid(const TranslationUnitsState* tus) {
    return tus->translation_unit_count >= 0 &&
           tus->translation_unit_count <= TRANSLATION_UNITS_MAX;
}

static void translation_units_recount(TranslationUnitsState* tus) {
    tus->compiled_count = 0;
    for (int i = 0; i < tus->translation_unit_count; i++) {
        if (tus->entries[i].compiled) tus->compiled_count++;
    }
}

void translation_units_init(void* state_ptr) {
    TranslationUnitsState* tus = (TranslationUnitsState*)state_ptr;
    if (tus) memset(tus, 0, sizeof(*tus));
}

void translation_units_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and compiles nothing. */
    TranslationUnitsState* tus = (TranslationUnitsState*)state_ptr;
    if (tus && translation_units_count_valid(tus)) {
        translation_units_recount(tus);
    }
}

void translation_units_cleanup(void* state_ptr) {
    TranslationUnitsState* tus = (TranslationUnitsState*)state_ptr;
    if (tus) memset(tus, 0, sizeof(*tus));
}

int translation_units_add(TranslationUnitsState* tus, const TranslationUnitDescriptor* descriptor) {
    if (!tus || !translation_units_valid(descriptor) ||
        !translation_units_count_valid(tus) ||
        tus->translation_unit_count >= TRANSLATION_UNITS_MAX) {
        return -1;
    }
    for (int i = 0; i < tus->translation_unit_count; i++) {
        if (strcmp(tus->entries[i].source_path,
                   descriptor->source_path) == 0) {
            return -1;
        }
    }
    tus->entries[tus->translation_unit_count] = *descriptor;
    if (descriptor->compiled) tus->compiled_count++;
    return tus->translation_unit_count++;
}

const TranslationUnitDescriptor* translation_units_find(TranslationUnitsState* tus, const char* source_path) {
    if (!tus || !source_path || !translation_units_count_valid(tus)) {
        return NULL;
    }
    for (int i = 0; i < tus->translation_unit_count; i++) {
        if (strcmp(tus->entries[i].source_path, source_path) == 0) {
            return &tus->entries[i];
        }
    }
    return NULL;
}

int translation_units_count(TranslationUnitsState* tus) {
    return tus && translation_units_count_valid(tus)
               ? tus->translation_unit_count
               : 0;
}

int translation_units_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TranslationUnitReportMsg)) {
        return -1;
    }
    TranslationUnitReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    TranslationUnitDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.source_path, payload.source_path,
           sizeof(descriptor.source_path));
    descriptor.include_count = payload.include_count;
    descriptor.symbol_count = payload.symbol_count;
    descriptor.compiled = payload.compiled;
    return translation_units_add(&state, &descriptor) < 0 ? -1 : 0;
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
