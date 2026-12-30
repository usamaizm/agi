#include "object.h"
#include "memory_safety.h"
#include <string.h>

static ObjectState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL; empty only where allow_empty. */
static int object_padded_field(const char* field, size_t size,
                               int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int object_fits(const char* text, size_t size) {
    return text && text[0] != '\0' && strlen(text) < size;
}

void object_init(void* state_ptr) {
    ObjectState* os = (ObjectState*)state_ptr;
    if (os) memset(os, 0, sizeof(*os));
}

void object_run(void* state_ptr) {
    /* Ticking activates nothing and moves no flag. */
    (void)state_ptr;
}

void object_cleanup(void* state_ptr) {
    ObjectState* os = (ObjectState*)state_ptr;
    if (os) memset(os, 0, sizeof(*os));
}

void object_define(ObjectState* os, int id, const char* name, const char* type, const char* owner_module) {
    if (!os || id < 1 ||
        !object_fits(name, sizeof(os->current.name)) ||
        !object_fits(type, sizeof(os->current.type)) ||
        !object_fits(owner_module, sizeof(os->current.owner_module))) {
        return;
    }
    memset(&os->current, 0, sizeof(os->current));
    os->current.id = id;
    safe_strcpy(os->current.name, name, sizeof(os->current.name));
    safe_strcpy(os->current.type, type, sizeof(os->current.type));
    safe_strcpy(os->current.owner_module, owner_module, sizeof(os->current.owner_module));
    os->initialized = 1;
}

void object_set_active(ObjectState* os, int active) {
    if (!os || !os->initialized ||
        (active != 0 && active != 1)) {
        return;
    }
    os->current.active = active;
}

const ObjectDescriptor* object_descriptor(ObjectState* os) {
    if (!os || !os->initialized) return NULL;
    return &os->current;
}

int object_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ObjectReportMsg)) {
        return -1;
    }
    ObjectReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.id < 1 ||
        !object_padded_field(payload.name, sizeof(payload.name), 0) ||
        !object_padded_field(payload.type, sizeof(payload.type), 0) ||
        !object_padded_field(payload.owner_module,
                             sizeof(payload.owner_module), 0) ||
        (payload.active != 0 && payload.active != 1)) {
        return -1;
    }
    memset(&state.current, 0, sizeof(state.current));
    state.current.id = payload.id;
    safe_strcpy(state.current.name, payload.name, sizeof(state.current.name));
    safe_strcpy(state.current.type, payload.type, sizeof(state.current.type));
    safe_strcpy(state.current.owner_module, payload.owner_module, sizeof(state.current.owner_module));
    state.current.active = payload.active;
    state.initialized = 1;
    return 0;
}

ObjectState* object_module_state(void) {
    return &state;
}

Module* object_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "object", &state, object_init, object_run, object_cleanup);
    }
    return &m;
}
