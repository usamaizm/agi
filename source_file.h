#ifndef SOURCE_FILE_H
#define SOURCE_FILE_H

#include "module.h"

#define SOURCE_FILE_PATH_MAX 160

typedef struct {
    char path[SOURCE_FILE_PATH_MAX];
    char module_name[32];
    int line_count;
    int function_count;
    int modified;
} SourceFileDescriptor;

typedef struct {
    SourceFileDescriptor current;
    int initialized;
} SourceFileState;

void source_file_init(void* state);
void source_file_run(void* state);
void source_file_cleanup(void* state);

void source_file_define(SourceFileState* sf, const char* path, const char* module_name);
void source_file_set_counts(SourceFileState* sf, int line_count, int function_count);
void source_file_set_modified(SourceFileState* sf, int modified);
const SourceFileDescriptor* source_file_descriptor(SourceFileState* sf);

SourceFileState* source_file_module_state(void);
Module* source_file_module(void);

#endif
