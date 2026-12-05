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

int identifications_register(IdentificationsState* is, const char* name, int type);
IdentificationState* identifications_lookup(IdentificationsState* is, int id);
int identifications_find_by_name(IdentificationsState* is, const char* name);
void identifications_verify_all(IdentificationsState* is);
int identifications_count(IdentificationsState* is);

IdentificationsState* identifications_module_state(void);
Module* identifications_module(void);

#endif
