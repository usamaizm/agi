#ifndef NAMESPACES_H
#define NAMESPACES_H

#include "namespace.h"

#define NAMESPACES_MAX 256

typedef struct {
    NamespaceDescriptor entries[NAMESPACES_MAX];
    int namespace_count;
    int active_count;
} NamespacesState;

void namespaces_init(void* state);
void namespaces_run(void* state);
void namespaces_cleanup(void* state);

int namespaces_add(NamespacesState* ns, const NamespaceDescriptor* descriptor);
const NamespaceDescriptor* namespaces_find(NamespacesState* ns, const char* name);
int namespaces_count(NamespacesState* ns);

NamespacesState* namespaces_module_state(void);
Module* namespaces_module(void);

#endif
