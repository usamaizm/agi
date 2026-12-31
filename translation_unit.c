#include "translation_unit.h"
#include "memory_safety.h"
#include <string.h>

static TranslationUnitState state = {0};

/* Nonempty text NUL-terminated within the field,
 * zero-padded past the NUL. */
static int translation_unit_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int translation_unit_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void translation_unit_init(void* state_ptr) {
    TranslationUnitState* tu = (TranslationUnitState*)state_ptr;
    if (tu) memset(tu, 0, sizeof(*tu));
}

void translation_unit_run(void* state_ptr) {
    /* Ticking compiles nothing and moves no count. */
    (void)state_ptr;
}

void translation_unit_cleanup(void* state_ptr) {
    TranslationUnitState* tu = (TranslationUnitState*)state_ptr;
    if (tu) memset(tu, 0, sizeof(*tu));
}

void translation_unit_define(TranslationUnitState* tu, const char* source_path) {
    if (!tu || !translation_unit_fits(source_path,
                                      sizeof(tu->current.source_path))) {
        return;
    }
    memset(&tu->current, 0, sizeof(tu->current));
    safe_strcpy(tu->current.source_path, source_path,
                sizeof(tu->current.source_path));
    tu->initialized = 1;
}

void translation_unit_set_counts(TranslationUnitState* tu, int include_count, int symbol_count) {
    if (!tu || !tu->initialized || include_count < 0 ||
        symbol_count < 0) {
        return;
    }
    tu->current.include_count = include_count;
    tu->current.symbol_count = symbol_count;
}

void translation_unit_set_compiled(TranslationUnitState* tu, int compiled) {
    if (!tu || !tu->initialized || (compiled != 0 && compiled != 1)) {
        return;
    }
    tu->current.compiled = compiled;
}

const TranslationUnitDescriptor* translation_unit_descriptor(TranslationUnitState* tu) {
    if (!tu || !tu->initialized) return NULL;
    return &tu->current;
}

int translation_unit_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TranslationUnitReportMsg)) {
        return -1;
    }
    TranslationUnitReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!translation_unit_padded_field(payload.source_path,
                                       sizeof(payload.source_path)) ||
        payload.include_count < 0 || payload.symbol_count < 0 ||
        (payload.compiled != 0 && payload.compiled != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    safe_strcpy(state.current.source_path, payload.source_path,
                sizeof(state.current.source_path));
    state.current.include_count = payload.include_count;
    state.current.symbol_count = payload.symbol_count;
    state.current.compiled = payload.compiled;
    state.initialized = 1;
    return 0;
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
