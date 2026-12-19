#include "objects.h"
#include <limits.h>
#include <string.h>

static ObjectsState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int objects_field(const char* field, size_t size,
                         int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int objects_valid(const ObjectDescriptor* d) {
    return d && d->id >= 1 && d->id < INT_MAX &&
           objects_field(d->name, sizeof(d->name), 0) &&
           objects_field(d->type, sizeof(d->type), 0) &&
           objects_field(d->owner_module, sizeof(d->owner_module), 0) &&
           (d->active == 0 || d->active == 1);
}

static int objects_count_valid(const ObjectsState* os) {
    return os->object_count >= 0 &&
           os->object_count <= OBJECTS_MAX;
}

static void objects_recount(ObjectsState* os) {
    os->active_count = 0;
    for (int i = 0; i < os->object_count; i++) {
        if (os->entries[i].active) os->active_count++;
    }
}

void objects_init(void* state_ptr) {
    ObjectsState* os = (ObjectsState*)state_ptr;
    if (!os) return;
    memset(os, 0, sizeof(*os));
    os->next_id = 1;
}

void objects_run(void* state_ptr) {
    /* The derived count is exact on append; ticking only
     * recomputes the same exact value and activates
     * nothing. */
    ObjectsState* os = (ObjectsState*)state_ptr;
    if (os && objects_count_valid(os)) objects_recount(os);
}

void objects_cleanup(void* state_ptr) {
    ObjectsState* os = (ObjectsState*)state_ptr;
    if (os) memset(os, 0, sizeof(*os));
}

int objects_add(ObjectsState* os, const ObjectDescriptor* descriptor) {
    if (!os || !objects_valid(descriptor) ||
        !objects_count_valid(os) ||
        os->object_count >= OBJECTS_MAX) {
        return -1;
    }
    for (int i = 0; i < os->object_count; i++) {
        if (strcmp(os->entries[i].name, descriptor->name) == 0 ||
            os->entries[i].id == descriptor->id) {
            return -1;
        }
    }
    os->entries[os->object_count] = *descriptor;
    if (descriptor->active) os->active_count++;
    if (descriptor->id >= os->next_id) {
        os->next_id = descriptor->id + 1;
    }
    return os->object_count++;
}

const ObjectDescriptor* objects_find(ObjectsState* os, const char* name) {
    if (!os || !name || !objects_count_valid(os)) return NULL;
    for (int i = 0; i < os->object_count; i++) {
        if (strcmp(os->entries[i].name, name) == 0) return &os->entries[i];
    }
    return NULL;
}

int objects_set_active(ObjectsState* os, const char* name, int active) {
    if (!os || !name || !objects_count_valid(os) ||
        (active != 0 && active != 1)) {
        return -1;
    }
    for (int i = 0; i < os->object_count; i++) {
        if (strcmp(os->entries[i].name, name) == 0) {
            os->entries[i].active = active;
            objects_recount(os);
            return 0;
        }
    }
    return -1;
}

int objects_count(ObjectsState* os) {
    return os && objects_count_valid(os) ? os->object_count : 0;
}

int objects_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ObjectReportMsg)) {
        return -1;
    }
    ObjectReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    ObjectDescriptor descriptor;
    memset(&descriptor, 0, sizeof(descriptor));
    descriptor.id = payload.id;
    memcpy(descriptor.name, payload.name, sizeof(descriptor.name));
    memcpy(descriptor.type, payload.type, sizeof(descriptor.type));
    memcpy(descriptor.owner_module, payload.owner_module,
           sizeof(descriptor.owner_module));
    descriptor.active = payload.active;
    return objects_add(&state, &descriptor) < 0 ? -1 : 0;
}

ObjectsState* objects_module_state(void) {
    return &state;
}

Module* objects_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "objects", &state, objects_init, objects_run, objects_cleanup);
    }
    return &m;
}
