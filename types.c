#include "types.h"
#include <string.h>

static TypesState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int types_field(const char* field, size_t size,
                       int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int types_valid(const TypeDescriptor* d) {
    return d &&
           types_field(d->name, sizeof(d->name), 0) &&
           types_field(d->kind, sizeof(d->kind), 0) &&
           d->pointer_depth >= 0 &&
           (d->is_const == 0 || d->is_const == 1);
}

static int types_count_valid(const TypesState* ts) {
    return ts->type_count >= 0 &&
           ts->type_count <= TYPES_MAX;
}

static void types_recount(TypesState* ts) {
    ts->pointer_type_count = 0;
    for (int i = 0; i < ts->type_count; i++) {
        if (ts->entries[i].pointer_depth > 0) ts->pointer_type_count++;
    }
}

void types_init(void* state_ptr) {
    TypesState* ts = (TypesState*)state_ptr;
    if (ts) memset(ts, 0, sizeof(*ts));
}

void types_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value. */
    TypesState* ts = (TypesState*)state_ptr;
    if (ts && types_count_valid(ts)) types_recount(ts);
}

void types_cleanup(void* state_ptr) {
    TypesState* ts = (TypesState*)state_ptr;
    if (ts) memset(ts, 0, sizeof(*ts));
}

int types_add(TypesState* ts, const TypeDescriptor* descriptor) {
    if (!ts || !types_valid(descriptor) ||
        !types_count_valid(ts) ||
        ts->type_count >= TYPES_MAX) {
        return -1;
    }
    for (int i = 0; i < ts->type_count; i++) {
        if (strcmp(ts->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    ts->entries[ts->type_count] = *descriptor;
    if (descriptor->pointer_depth > 0) ts->pointer_type_count++;
    return ts->type_count++;
}

const TypeDescriptor* types_find(TypesState* ts, const char* name) {
    if (!ts || !name || !types_count_valid(ts)) return NULL;
    for (int i = 0; i < ts->type_count; i++) {
        if (strcmp(ts->entries[i].name, name) == 0) return &ts->entries[i];
    }
    return NULL;
}

int types_count(TypesState* ts) {
    return ts && types_count_valid(ts) ? ts->type_count : 0;
}

int types_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(TypeReportMsg)) {
        return -1;
    }
    TypeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.size_bytes > (uint64_t)SIZE_MAX) return -1;
    TypeDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.kind, payload.kind, sizeof(descriptor.kind));
    descriptor.size_bytes = (size_t)payload.size_bytes;
    descriptor.pointer_depth = payload.pointer_depth;
    descriptor.is_const = payload.is_const;
    return types_add(&state, &descriptor) < 0 ? -1 : 0;
}

TypesState* types_module_state(void) {
    return &state;
}

Module* types_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "types", &state, types_init, types_run, types_cleanup);
    }
    return &m;
}
