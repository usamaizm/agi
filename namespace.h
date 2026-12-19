#ifndef NAMESPACE_H
#define NAMESPACE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Records exactly: an empty/over-long name or an over-long
 * parent is a no-op (never truncated into a collision);
 * a NULL or empty parent is the root. Symbol count and
 * the active flag reset instead of carrying over stale,
 * and defining invents no activity. */
void namespace_define(NamespaceState* ns, const char* name, const char* parent);
/* Exact count on a defined namespace; a negative count
 * and an undefined namespace are a no-op. */
void namespace_set_symbol_count(NamespaceState* ns, int symbol_count);
const NamespaceDescriptor* namespace_descriptor(NamespaceState* ns);

/* Binary MSG_NOTIFY payload for namespace_handle_message
 * and namespaces_handle_message: one producer-reported
 * namespace descriptor, recorded exactly; activity is
 * the producer's assertion only. */
typedef struct {
    char name[NAMESPACE_NAME_MAX];   /* nonempty, zero-padded */
    char parent[NAMESPACE_NAME_MAX]; /* may be empty (root), zero-padded */
    int32_t symbol_count;            /* >= 0 */
    int32_t active;                  /* exactly 0/1 */
} NamespaceReportMsg;

/* Real handler (dummy-handler tranche 19): MSG_NOTIFY
 * NamespaceReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int namespace_handle_message(const Message* msg);

NamespaceState* namespace_module_state(void);
Module* namespace_module(void);

#endif
