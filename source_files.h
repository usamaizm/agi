#ifndef SOURCE_FILES_H
#define SOURCE_FILES_H

#include "source_file.h"

#define SOURCE_FILES_MAX 512

typedef struct {
    SourceFileDescriptor entries[SOURCE_FILES_MAX];
    int source_file_count;
    int modified_count;
} SourceFilesState;

void source_files_init(void* state);
void source_files_run(void* state);
void source_files_cleanup(void* state);

int source_files_add(SourceFilesState* sfs, const SourceFileDescriptor* descriptor);
const SourceFileDescriptor* source_files_find(SourceFilesState* sfs, const char* path);
int source_files_count(SourceFilesState* sfs);

SourceFilesState* source_files_module_state(void);
Module* source_files_module(void);

#endif
