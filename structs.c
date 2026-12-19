#include "structs.h"
#include <string.h>

static StructsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int structs_field(const char* field, size_t size,
                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int structs_valid(const StructDescriptor* d) {
    return d &&
           structs_field(d->name, sizeof(d->name), 0) &&
           d->field_count >= 0 &&
           (d->field_count == 0 || d->size_bytes > 0) &&
           (d->packed == 0 || d->packed == 1);
}

static int structs_count_valid(const StructsState* ss) {
    return ss->struct_count >= 0 &&
           ss->struct_count <= STRUCTS_MAX;
}

static void structs_recount(StructsState* ss) {
    ss->packed_count = 0;
    for (int i = 0; i < ss->struct_count; i++) {
        if (ss->entries[i].packed) ss->packed_count++;
    }
}

void structs_init(void* state_ptr) {
    StructsState* ss = (StructsState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

void structs_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and lays out
     * nothing. */
    StructsState* ss = (StructsState*)state_ptr;
    if (ss && structs_count_valid(ss)) structs_recount(ss);
}

void structs_cleanup(void* state_ptr) {
    StructsState* ss = (StructsState*)state_ptr;
    if (ss) memset(ss, 0, sizeof(*ss));
}

int structs_add(StructsState* ss, const StructDescriptor* descriptor) {
    if (!ss || !structs_valid(descriptor) ||
        !structs_count_valid(ss) ||
        ss->struct_count >= STRUCTS_MAX) {
        return -1;
    }
    for (int i = 0; i < ss->struct_count; i++) {
        if (strcmp(ss->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    ss->entries[ss->struct_count] = *descriptor;
    if (descriptor->packed) ss->packed_count++;
    return ss->struct_count++;
}

const StructDescriptor* structs_find(StructsState* ss, const char* name) {
    if (!ss || !name || !structs_count_valid(ss)) return NULL;
    for (int i = 0; i < ss->struct_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) return &ss->entries[i];
    }
    return NULL;
}

int structs_set_packed(StructsState* ss, const char* name, int packed) {
    if (!ss || !name || !structs_count_valid(ss) ||
        (packed != 0 && packed != 1)) {
        return -1;
    }
    for (int i = 0; i < ss->struct_count; i++) {
        if (strcmp(ss->entries[i].name, name) == 0) {
            ss->entries[i].packed = packed;
            structs_recount(ss);
            return 0;
        }
    }
    return -1;
}

int structs_count(StructsState* ss) {
    return ss && structs_count_valid(ss) ? ss->struct_count : 0;
}

int structs_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(StructReportMsg)) {
        return -1;
    }
    StructReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.size_bytes > (uint64_t)SIZE_MAX) return -1;
    StructDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    descriptor.size_bytes = (size_t)payload.size_bytes;
    descriptor.field_count = payload.field_count;
    descriptor.packed = payload.packed;
    return structs_add(&state, &descriptor) < 0 ? -1 : 0;
}

StructsState* structs_module_state(void) {
    return &state;
}

Module* structs_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "structs", &state, structs_init, structs_run, structs_cleanup);
    }
    return &m;
}
