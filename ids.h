#ifndef IDS_H
#define IDS_H

#include "module.h"

#define MAX_IDS 128

typedef struct {
    int issued_ids[MAX_IDS];
    int count;
    int max;
    int recycled_count;
} IdsState;

void ids_init(void* state);
void ids_run(void* state);
void ids_cleanup(void* state);

int ids_issue(IdsState* is);
void ids_recycle(IdsState* is, int id);
int ids_is_valid(IdsState* is, int id);
int ids_count(IdsState* is);

IdsState* ids_module_state(void);
Module* ids_module(void);

#endif
