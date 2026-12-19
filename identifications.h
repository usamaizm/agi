#ifndef IDENTIFICATIONS_H
#define IDENTIFICATIONS_H

#include "module.h"
#include "identification.h"

#define MAX_ENTRIES 64

typedef struct {
    IdentificationState entries[MAX_ENTRIES];
    int count;
    int last_lookup;
} IdentificationsState;

void identifications_init(void* state);
void identifications_run(void* state);
void identifications_cleanup(void* state);

/* Register a new identification under a freshly issued id.
 * Empty or over-long names, negative types, duplicate names,
 * and a full table reject (-1) without consuming an id. The
 * entry is recorded unverified. */
int identifications_register(IdentificationsState* is,
                             const char* name, int type);
IdentificationState* identifications_lookup(IdentificationsState* is,
                                            int id);
int identifications_find_by_name(IdentificationsState* is,
                                 const char* name);
/* Explicit producer assertion only, over recorded entries.
 * Message handlers never call this. */
void identifications_verify_all(IdentificationsState* is);
int identifications_count(IdentificationsState* is);

/* Real handler (dummy-handler tranche 9): MSG_NOTIFY
 * IdentificationMsg appends the producer-reported identification
 * exactly and unverified. Duplicate ids or names, a full table,
 * unknown types, and malformed payloads reject (-1) with state
 * untouched. */
int identifications_handle_message(const Message* msg);

IdentificationsState* identifications_module_state(void);
Module* identifications_module(void);

#endif
