#ifndef HEADER_FILE_H
#define HEADER_FILE_H

#include "module.h"
#include "port.h"
#include <stdint.h>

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

/* Records exactly: empty/over-long path or over-long guard
 * is a no-op (never truncated); a NULL/empty guard means
 * no guard, and counts reset instead of carrying over. */
void header_file_define(HeaderFileState* hf, const char* path, const char* guard);
/* Exact counts on a defined file; negative counts and an
 * undefined file are a no-op. */
void header_file_set_counts(HeaderFileState* hf, int declarations, int includes);
const HeaderFileDescriptor* header_file_descriptor(HeaderFileState* hf);

/* Binary MSG_NOTIFY payload for header_file_handle_message
 * and header_files_handle_message: one producer-reported
 * header descriptor, recorded exactly. */
typedef struct {
    char path[HEADER_FILE_PATH_MAX]; /* nonempty, zero-padded */
    char guard[64];                  /* zero-padded; empty iff has_guard is 0 */
    int32_t declaration_count;       /* >= 0 */
    int32_t include_count;           /* >= 0 */
    int32_t has_guard;               /* exactly 0/1, consistent with guard */
} HeaderFileReportMsg;

/* Real handler (dummy-handler tranche 18): MSG_NOTIFY
 * HeaderFileReportMsg records the producer-reported
 * descriptor exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int header_file_handle_message(const Message* msg);

HeaderFileState* header_file_module_state(void);
Module* header_file_module(void);

#endif
