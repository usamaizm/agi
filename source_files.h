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

/* Appends exactly: an invalid descriptor, a duplicate path,
 * and a full table reject (-1) instead of silently
 * replacing an entry; modified_count is exact on append. */
int source_files_add(SourceFilesState* sfs, const SourceFileDescriptor* descriptor);
const SourceFileDescriptor* source_files_find(SourceFilesState* sfs, const char* path);
int source_files_count(SourceFilesState* sfs);

/* Real handler (dummy-handler tranche 18): MSG_NOTIFY
 * SourceFileReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int source_files_handle_message(const Message* msg);

SourceFilesState* source_files_module_state(void);
Module* source_files_module(void);

#endif
