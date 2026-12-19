#ifndef SOURCE_FILE_H
#define SOURCE_FILE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Records exactly: empty/over-long path or module name is a
 * no-op (never truncated into a collision), and counts and
 * the modified flag reset instead of carrying over stale. */
void source_file_define(SourceFileState* sf, const char* path, const char* module_name);
/* Exact counts on a defined file; negative counts and an
 * undefined file are a no-op. */
void source_file_set_counts(SourceFileState* sf, int line_count, int function_count);
/* Exactly 0/1 on a defined file; anything else is a no-op. */
void source_file_set_modified(SourceFileState* sf, int modified);
const SourceFileDescriptor* source_file_descriptor(SourceFileState* sf);

/* Binary MSG_NOTIFY payload for source_file_handle_message
 * and source_files_handle_message: one producer-reported
 * source file descriptor, recorded exactly. */
typedef struct {
    char path[SOURCE_FILE_PATH_MAX]; /* nonempty, zero-padded */
    char module_name[32];            /* nonempty, zero-padded */
    int32_t line_count;              /* >= 0 */
    int32_t function_count;          /* >= 0 */
    int32_t modified;                /* exactly 0/1 */
} SourceFileReportMsg;

/* Real handler (dummy-handler tranche 18): MSG_NOTIFY
 * SourceFileReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int source_file_handle_message(const Message* msg);

SourceFileState* source_file_module_state(void);
Module* source_file_module(void);

#endif
