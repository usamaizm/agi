#include "fields.h"
#include <stdint.h>
#include <string.h>

static FieldsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int fields_field(const char* field, size_t size,
                        int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int fields_valid(const FieldDescriptor* d) {
    return d &&
           fields_field(d->name, sizeof(d->name), 0) &&
           fields_field(d->type_name, sizeof(d->type_name), 0) &&
           d->size_bytes > 0 &&
           (d->mutable_flag == 0 || d->mutable_flag == 1);
}

static int fields_count_valid(const FieldsState* fs) {
    return fs->field_count >= 0 &&
           fs->field_count <= FIELDS_MAX;
}

static void fields_recount(FieldsState* fs) {
    size_t total = 0;
    for (int i = 0; i < fs->field_count; i++) {
        if (fs->entries[i].size_bytes > SIZE_MAX - total) {
            total = SIZE_MAX;
            break;
        }
        total += fs->entries[i].size_bytes;
    }
    fs->total_size_bytes = total;
}

void fields_init(void* state_ptr) {
    FieldsState* fs = (FieldsState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

void fields_run(void* state_ptr) {
    /* The derived total is exact on append; ticking only
     * recomputes the same exact value. */
    FieldsState* fs = (FieldsState*)state_ptr;
    if (fs && fields_count_valid(fs)) fields_recount(fs);
}

void fields_cleanup(void* state_ptr) {
    FieldsState* fs = (FieldsState*)state_ptr;
    if (fs) memset(fs, 0, sizeof(*fs));
}

int fields_add(FieldsState* fs, const FieldDescriptor* descriptor) {
    if (!fs || !fields_valid(descriptor) ||
        !fields_count_valid(fs) ||
        fs->field_count >= FIELDS_MAX ||
        descriptor->size_bytes > SIZE_MAX - fs->total_size_bytes) {
        return -1;
    }
    for (int i = 0; i < fs->field_count; i++) {
        if (strcmp(fs->entries[i].name, descriptor->name) == 0) {
            return -1;
        }
    }
    fs->entries[fs->field_count] = *descriptor;
    fs->total_size_bytes += descriptor->size_bytes;
    return fs->field_count++;
}

const FieldDescriptor* fields_find(FieldsState* fs, const char* name) {
    if (!fs || !name || !fields_count_valid(fs)) return NULL;
    for (int i = 0; i < fs->field_count; i++) {
        if (strcmp(fs->entries[i].name, name) == 0) return &fs->entries[i];
    }
    return NULL;
}

int fields_count(FieldsState* fs) {
    return fs && fields_count_valid(fs) ? fs->field_count : 0;
}

int fields_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FieldReportMsg)) {
        return -1;
    }
    FieldReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.offset_bytes > (uint64_t)SIZE_MAX ||
        payload.size_bytes > (uint64_t)SIZE_MAX) {
        return -1;
    }
    FieldDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.type_name, payload.type_name,
           sizeof(descriptor.type_name));
    descriptor.offset_bytes = (size_t)payload.offset_bytes;
    descriptor.size_bytes = (size_t)payload.size_bytes;
    descriptor.mutable_flag = payload.mutable_flag;
    return fields_add(&state, &descriptor) < 0 ? -1 : 0;
}

FieldsState* fields_module_state(void) {
    return &state;
}

Module* fields_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "fields", &state, fields_init, fields_run, fields_cleanup);
    }
    return &m;
}
