#include "symbols.h"
#include <string.h>

static SymbolsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int symbols_field(const char* field, size_t size,
                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int symbols_valid(const SymbolDescriptor* d) {
    return d &&
           symbols_field(d->name, sizeof(d->name), 0) &&
           symbols_field(d->kind, sizeof(d->kind), 0) &&
           symbols_field(d->owner_module, sizeof(d->owner_module), 0) &&
           (d->exported == 0 || d->exported == 1) &&
           (d->resolved == 0 || d->resolved == 1);
}

static int symbols_count_valid(const SymbolsState* ss) {
    return ss->symbol_count >= 0 &&
           ss->symbol_count <= SYMBOLS_MAX;
}

static void symbols_recount(SymbolsState* ss) {
    ss->unresolved_count = 0;
    for (int i = 0; i < ss->symbol_count; i++) {
        if (!ss->entries[i].resolved) ss->unresolved_count++;
    }
}

void symbols_init(void* state_ptr) {
    SymbolsState* ss = (SymbolsState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

void symbols_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and resolves nothing. */
    SymbolsState* ss = (SymbolsState*)state_ptr;
    if (ss && symbols_count_valid(ss)) symbols_recount(ss);
}

void symbols_cleanup(void* state_ptr) {
    SymbolsState* ss = (SymbolsState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

int symbols_add(SymbolsState* ss, const SymbolDescriptor* descriptor) {
    if (!ss || !symbols_valid(descriptor) ||
        !symbols_count_valid(ss) ||
        ss->symbol_count >= SYMBOLS_MAX) {
        return -1;
    }
    for (int i = 0; i < ss->symbol_count; i++) {
        if (strcmp(ss->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    ss->entries[ss->symbol_count] = *descriptor;
    if (!descriptor->resolved) ss->unresolved_count++;
    return ss->symbol_count++;
}

const SymbolDescriptor* symbols_find(SymbolsState* ss, const char* name) {
    if (!ss || !name || !symbols_count_valid(ss)) return NULL;
    for (int i = 0; i < ss->symbol_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) return &ss->entries[i];
    }
    return NULL;
}

int symbols_set_resolved(SymbolsState* ss, const char* name, int resolved) {
    if (!ss || !name || !symbols_count_valid(ss) ||
        (resolved != 0 && resolved != 1)) {
        return -1;
    }
    for (int i = 0; i < ss->symbol_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) {
            if (ss->entries[i].resolved != resolved) {
                ss->entries[i].resolved = resolved;
                ss->unresolved_count += resolved ? -1 : 1;
            }
            return 0;
        }
    }
    return -1;
}

int symbols_count(SymbolsState* ss) {
    return ss && symbols_count_valid(ss) ? ss->symbol_count : 0;
}

int symbols_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SymbolReportMsg)) {
        return -1;
    }
    SymbolReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    SymbolDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.kind, payload.kind, sizeof(descriptor.kind));
    memcpy(descriptor.owner_module, payload.owner_module,
           sizeof(descriptor.owner_module));
    descriptor.exported = payload.exported;
    descriptor.resolved = payload.resolved;
    return symbols_add(&state, &descriptor) < 0 ? -1 : 0;
}

SymbolsState* symbols_module_state(void) {
    return &state;
}

Module* symbols_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "symbols", &state, symbols_init, symbols_run, symbols_cleanup);
    }
    return &m;
}
