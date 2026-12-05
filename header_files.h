#ifndef HEADER_FILES_H
#define HEADER_FILES_H

#include "header_file.h"

#define HEADER_FILES_MAX 512

typedef struct {
    HeaderFileDescriptor entries[HEADER_FILES_MAX];
    int header_file_count;
    int missing_guard_count;
} HeaderFilesState;

void header_files_init(void* state);
void header_files_run(void* state);
void header_files_cleanup(void* state);

int header_files_add(HeaderFilesState* hfs, const HeaderFileDescriptor* descriptor);
const HeaderFileDescriptor* header_files_find(HeaderFilesState* hfs, const char* path);
int header_files_count(HeaderFilesState* hfs);

HeaderFilesState* header_files_module_state(void);
Module* header_files_module(void);

#endif
