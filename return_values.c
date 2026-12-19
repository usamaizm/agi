#include "return_values.h"
#include <string.h>

static ReturnValuesState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int return_values_field(const char* field, size_t size,
                               int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int return_values_valid(const ReturnValueDescriptor* d) {
    return d &&
           return_values_field(d->type_name, sizeof(d->type_name), 0) &&
           return_values_field(d->meaning, sizeof(d->meaning), 1) &&
           (d->nullable == 0 || d->nullable == 1);
}

static int return_values_count_valid(const ReturnValuesState* rs) {
    return rs->return_value_count >= 0 &&
           rs->return_value_count <= RETURN_VALUES_MAX;
}

static void return_values_recount(ReturnValuesState* rs) {
    rs->nullable_count = 0;
    for (int i = 0; i < rs->return_value_count; i++) {
        if (rs->entries[i].nullable) rs->nullable_count++;
    }
}

void return_values_init(void* state_ptr) {
    ReturnValuesState* rs = (ReturnValuesState*)state_ptr;
    if (rs) memset(rs, 0, sizeof(*rs));
}

void return_values_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value. */
    ReturnValuesState* rs = (ReturnValuesState*)state_ptr;
    if (rs && return_values_count_valid(rs)) return_values_recount(rs);
}

void return_values_cleanup(void* state_ptr) {
    ReturnValuesState* rs = (ReturnValuesState*)state_ptr;
    if (rs) memset(rs, 0, sizeof(*rs));
}

int return_values_add(ReturnValuesState* rs, const ReturnValueDescriptor* descriptor) {
    if (!rs || !return_values_valid(descriptor) ||
        !return_values_count_valid(rs) ||
        rs->return_value_count >= RETURN_VALUES_MAX) {
        return -1;
    }
    for (int i = 0; i < rs->return_value_count; i++) {
        const ReturnValueDescriptor* e = &rs->entries[i];
        if (strcmp(e->type_name, descriptor->type_name) == 0 &&
            strcmp(e->meaning, descriptor->meaning) == 0 &&
            e->nullable == descriptor->nullable &&
            e->error_code == descriptor->error_code) {
            return -1;
        }
    }
    rs->entries[rs->return_value_count] = *descriptor;
    if (descriptor->nullable) rs->nullable_count++;
    return rs->return_value_count++;
}

const ReturnValueDescriptor* return_values_get(ReturnValuesState* rs, int index) {
    if (!rs || !return_values_count_valid(rs) || index < 0 ||
        index >= rs->return_value_count) {
        return NULL;
    }
    return &rs->entries[index];
}

int return_values_count(ReturnValuesState* rs) {
    return rs && return_values_count_valid(rs)
               ? rs->return_value_count
               : 0;
}

int return_values_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReturnValueReportMsg)) {
        return -1;
    }
    ReturnValueReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ReturnValueDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.type_name, payload.type_name,
           sizeof(descriptor.type_name));
    memcpy(descriptor.meaning, payload.meaning,
           sizeof(descriptor.meaning));
    descriptor.nullable = payload.nullable;
    descriptor.error_code = payload.error_code;
    return return_values_add(&state, &descriptor) < 0 ? -1 : 0;
}

ReturnValuesState* return_values_module_state(void) {
    return &state;
}

Module* return_values_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "return_values", &state, return_values_init, return_values_run, return_values_cleanup);
    }
    return &m;
}
