#ifndef OBJECTS_H
#define OBJECTS_H

#include "object.h"

#define OBJECTS_MAX 256

typedef struct {
    ObjectDescriptor entries[OBJECTS_MAX];
    int object_count;
    int active_count;
    int next_id;
} ObjectsState;

void objects_init(void* state);
void objects_run(void* state);
void objects_cleanup(void* state);

int objects_add(ObjectsState* os, const ObjectDescriptor* descriptor);
const ObjectDescriptor* objects_find(ObjectsState* os, const char* name);
int objects_set_active(ObjectsState* os, const char* name, int active);
int objects_count(ObjectsState* os);

ObjectsState* objects_module_state(void);
Module* objects_module(void);

#endif
