#ifndef ID_H
#define ID_H

#include "module.h"

#define MAX_ID 2147483647

typedef struct {
    int next_id;
    int last_issued;
    char prefix[16];
    int issued_count;
} IdState;

void id_init(void* state);
void id_run(void* state);
void id_cleanup(void* state);

int id_next(IdState* is);
int id_peek(IdState* is);
void id_reset(IdState* is);
void id_set_prefix(IdState* is, const char* prefix);

IdState* id_module_state(void);
Module* id_module(void);

#endif
