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

/* Appends exactly: an invalid descriptor, a duplicate
 * name, and a full table reject (-1) instead of silently
 * replacing an entry; active_count is exact on append. */
int namespaces_add(NamespacesState* ns, const NamespaceDescriptor* descriptor);
const NamespaceDescriptor* namespaces_find(NamespacesState* ns, const char* name);
int namespaces_count(NamespacesState* ns);

/* Real handler (dummy-handler tranche 19): MSG_NOTIFY
 * NamespaceReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int namespaces_handle_message(const Message* msg);

NamespacesState* namespaces_module_state(void);
Module* namespaces_module(void);

#endif
