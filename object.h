#ifndef OBJECT_H
#define OBJECT_H

#include "module.h"

#define OBJECT_NAME_MAX 64
#define OBJECT_TYPE_MAX 48

typedef struct {
    int id;
    char name[OBJECT_NAME_MAX];
    char type[OBJECT_TYPE_MAX];
    char owner_module[32];
    int active;
} ObjectDescriptor;

typedef struct {
    ObjectDescriptor current;
    int initialized;
} ObjectState;

void object_init(void* state);
void object_run(void* state);
void object_cleanup(void* state);

void object_define(ObjectState* os, int id, const char* name, const char* type, const char* owner_module);
void object_set_active(ObjectState* os, int active);
const ObjectDescriptor* object_descriptor(ObjectState* os);

ObjectState* object_module_state(void);
Module* object_module(void);

#endif
