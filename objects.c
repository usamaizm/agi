#include "objects.h"
#include <string.h>

static ObjectsState state = {0};

void objects_init(void* state_ptr) {
    ObjectsState* os = (ObjectsState*)state_ptr;
    if (!os) return;
    memset(os, 0, sizeof(ObjectsState));
    os->next_id = 1;
}

void objects_run(void* state_ptr) {
    ObjectsState* os = (ObjectsState*)state_ptr;
    if (!os) return;
    os->active_count = 0;
    for (int i = 0; i < os->object_count; i++) {
        if (os->entries[i].active) os->active_count++;
    }
}

void objects_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int objects_add(ObjectsState* os, const ObjectDescriptor* descriptor) {
    if (!os || !descriptor || os->object_count >= OBJECTS_MAX) return -1;
    ObjectDescriptor copy = *descriptor;
    if (copy.id <= 0) copy.id = os->next_id++;
    for (int i = 0; i < os->object_count; i++) {
        if (strcmp(os->entries[i].name, copy.name) == 0) {
            os->entries[i] = copy;
            return i;
        }
    }
    os->entries[os->object_count] = copy;
    return os->object_count++;
}

const ObjectDescriptor* objects_find(ObjectsState* os, const char* name) {
    if (!os || !name) return NULL;
    for (int i = 0; i < os->object_count; i++) {
        if (strcmp(os->entries[i].name, name) == 0) return &os->entries[i];
    }
    return NULL;
}

int objects_set_active(ObjectsState* os, const char* name, int active) {
    if (!os || !name) return -1;
    for (int i = 0; i < os->object_count; i++) {
        if (strcmp(os->entries[i].name, name) == 0) {
            os->entries[i].active = active ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

int objects_count(ObjectsState* os) {
    return os ? os->object_count : 0;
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
