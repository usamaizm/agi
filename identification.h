#ifndef IDENTIFICATION_H
#define IDENTIFICATION_H

#include "module.h"
#include <time.h>

typedef struct {
    int id;
    char name[64];
    int type;
    time_t created_at;
    int verified_flag;
    char metadata[128];
} IdentificationState;

void identification_init(void* state);
void identification_run(void* state);
void identification_cleanup(void* state);

void identification_create(IdentificationState* ids, int id, const char* name, int type);
void identification_verify(IdentificationState* ids);
int identification_is_verified(IdentificationState* ids);
void identification_get_name(IdentificationState* ids, char* out, int max);

IdentificationState* identification_module_state(void);
Module* identification_module(void);

#endif
