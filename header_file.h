#ifndef HEADER_FILE_H
#define HEADER_FILE_H

#include "module.h"

#define HEADER_FILE_PATH_MAX 160
#define HEADER_GUARD_MAX 96

typedef struct {
    char path[HEADER_FILE_PATH_MAX];
    char guard[HEADER_GUARD_MAX];
    int declaration_count;
    int include_count;
    int has_guard;
} HeaderFileDescriptor;

typedef struct {
    HeaderFileDescriptor current;
    int initialized;
} HeaderFileState;

void header_file_init(void* state);
void header_file_run(void* state);
void header_file_cleanup(void* state);

void header_file_define(HeaderFileState* hf, const char* path, const char* guard);
void header_file_set_counts(HeaderFileState* hf, int declarations, int includes);
const HeaderFileDescriptor* header_file_descriptor(HeaderFileState* hf);

HeaderFileState* header_file_module_state(void);
Module* header_file_module(void);

#endif
