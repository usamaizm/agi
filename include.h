#ifndef INCLUDE_H
#define INCLUDE_H

#include "module.h"

#define INCLUDE_PATH_MAX 160

typedef struct {
    char source_file[INCLUDE_PATH_MAX];
    char included_file[INCLUDE_PATH_MAX];
    int system_include;
    int resolved;
} IncludeDescriptor;

typedef struct {
    IncludeDescriptor current;
    int initialized;
} IncludeState;

void include_init(void* state);
void include_run(void* state);
void include_cleanup(void* state);

void include_define(IncludeState* is, const char* source_file, const char* included_file, int system_include);
void include_set_resolved(IncludeState* is, int resolved);
const IncludeDescriptor* include_descriptor(IncludeState* is);

IncludeState* include_module_state(void);
Module* include_module(void);

#endif
