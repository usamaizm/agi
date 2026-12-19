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

/* Appends exactly: an invalid descriptor, a duplicate path,
 * and a full table reject (-1) instead of silently
 * replacing an entry; missing_guard_count is exact on
 * append, not only after a tick. */
int header_files_add(HeaderFilesState* hfs, const HeaderFileDescriptor* descriptor);
const HeaderFileDescriptor* header_files_find(HeaderFilesState* hfs, const char* path);
int header_files_count(HeaderFilesState* hfs);

/* Real handler (dummy-handler tranche 18): MSG_NOTIFY
 * HeaderFileReportMsg appends the producer-reported
 * descriptor exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int header_files_handle_message(const Message* msg);

HeaderFilesState* header_files_module_state(void);
Module* header_files_module(void);

#endif
