#include "object.h"
#include <string.h>
#include "context.h"

static ObjectState state = {0};

void object_init(void* state_ptr) {
    ObjectState* os = (ObjectState*)state_ptr;
    if (!os) return;
    memset(os, 0, sizeof(ObjectState));
}

void object_run(void* state_ptr) {
    ObjectState* os = (ObjectState*)state_ptr;
    if (!os) return;
    if (os->initialized && os->current.active) {
        context_add_reward(0.1f, 0);
    }
}

void object_cleanup(void* state_ptr) {
    (void)state_ptr;
}

void object_define(ObjectState* os, int id, const char* name, const char* type, const char* owner_module) {
    if (!os || !name || !type || !owner_module) return;
    os->current.id = id;
    strncpy(os->current.name, name, sizeof(os->current.name) - 1);
    os->current.name[sizeof(os->current.name) - 1] = '\0';
    strncpy(os->current.type, type, sizeof(os->current.type) - 1);
    os->current.type[sizeof(os->current.type) - 1] = '\0';
    strncpy(os->current.owner_module, owner_module, sizeof(os->current.owner_module) - 1);
    os->current.owner_module[sizeof(os->current.owner_module) - 1] = '\0';
    os->current.active = 1;
    os->initialized = 1;
}

void object_set_active(ObjectState* os, int active) {
    if (!os) return;
    os->current.active = active ? 1 : 0;
}

const ObjectDescriptor* object_descriptor(ObjectState* os) {
    if (!os || !os->initialized) return NULL;
    return &os->current;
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
