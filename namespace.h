#ifndef NAMESPACE_H
#define NAMESPACE_H

#include "module.h"

#define NAMESPACE_NAME_MAX 64

typedef struct {
    char name[NAMESPACE_NAME_MAX];
    char parent[NAMESPACE_NAME_MAX];
    int symbol_count;
    int active;
} NamespaceDescriptor;

typedef struct {
    NamespaceDescriptor current;
    int initialized;
} NamespaceState;

void namespace_init(void* state);
void namespace_run(void* state);
void namespace_cleanup(void* state);

void namespace_define(NamespaceState* ns, const char* name, const char* parent);
void namespace_set_symbol_count(NamespaceState* ns, int symbol_count);
const NamespaceDescriptor* namespace_descriptor(NamespaceState* ns);

NamespaceState* namespace_module_state(void);
Module* namespace_module(void);

#endif
