#ifndef WRITE_H
#define WRITE_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define MAX_WRITE_BUFFER 1024
#ifndef MAX_FILE_PATH
#define MAX_FILE_PATH 256
#endif
#define MAX_WRITE_HISTORY 32

typedef struct {
    char path[MAX_FILE_PATH];
    char buffer[MAX_WRITE_BUFFER];
    int bytes_written;
    long write_count;
    size_t total_bytes_written;
    time_t last_write;
    char history[MAX_WRITE_HISTORY][MAX_FILE_PATH];
    int history_count;
    int append_mode;
} WriteState;

void write_init(void* state);
void write_run(void* state);
void write_cleanup(void* state);

/* Writes the content exactly: an over-long path, a full
 * history with a new path, a short write, or a failed
 * close rejects (-1) with state untouched instead of
 * silently truncating. Returns bytes written on success. */
int write_file(WriteState* w, const char* path, const char* content);
int write_append(WriteState* w, const char* path, const char* content);
/* Records exactly; over-long data is a no-op, never a
 * truncated buffer. */
void write_set_buffer(WriteState* w, const char* data);
const char* write_get_buffer(WriteState* w);
int write_get_bytes(WriteState* w);
/* Appends exactly; empty/over-long/duplicate paths and a
 * full history are a no-op, never a truncated entry. */
void write_add_to_history(WriteState* w, const char* path);

/* Binary MSG_NOTIFY payload for write_handle_message: one
 * producer-reported completed write. The buffer content is
 * not carried, so it is cleared (unreported), not stale. */
typedef struct {
    char path[128];              /* nonempty, zero-padded */
    int32_t bytes_written;       /* >= 0 */
    int32_t write_count;         /* >= 1 */
    int64_t total_bytes_written; /* >= bytes_written */
    int64_t last_write;          /* >= 0, producer-reported seconds */
    int32_t append_mode;         /* exactly 0 or 1 */
} WriteReportMsg;

/* Real handler (dummy-handler tranche 17): MSG_NOTIFY
 * WriteReportMsg records the producer-reported write
 * exactly and writes nothing. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int write_handle_message(const Message* msg);

WriteState* write_module_state(void);
Module* write_module(void);

#endif
