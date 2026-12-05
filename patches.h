#ifndef PATCHES_H
#define PATCHES_H

#include "patch.h"

#define PATCHES_MAX 256

typedef struct {
    PatchDescriptor entries[PATCHES_MAX];
    int patch_count;
    int applied_count;
    int next_id;
} PatchesState;

void patches_init(void* state);
void patches_run(void* state);
void patches_cleanup(void* state);

int patches_add(PatchesState* ps, const PatchDescriptor* descriptor);
int patches_set_applied(PatchesState* ps, int id, int applied);
int patches_count(PatchesState* ps);

PatchesState* patches_module_state(void);
Module* patches_module(void);

#endif
