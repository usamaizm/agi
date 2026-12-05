#ifndef PATCH_H
#define PATCH_H

#include "module.h"

#define PATCH_TEXT_MAX 160

typedef struct {
    int id;
    char target_file[PATCH_TEXT_MAX];
    char summary[PATCH_TEXT_MAX];
    int line_start;
    int line_end;
    int applied;
} PatchDescriptor;

typedef struct {
    PatchDescriptor current;
    int initialized;
} PatchState;

void patch_init(void* state);
void patch_run(void* state);
void patch_cleanup(void* state);

void patch_define(PatchState* ps, int id, const char* target_file, const char* summary);
void patch_set_lines(PatchState* ps, int line_start, int line_end);
void patch_set_applied(PatchState* ps, int applied);
const PatchDescriptor* patch_descriptor(PatchState* ps);

PatchState* patch_module_state(void);
Module* patch_module(void);

#endif
