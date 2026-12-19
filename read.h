#ifndef READ_H
#define READ_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define MAX_READ_BUFFER 1024
#define MAX_FILE_PATH 256
#define MAX_READ_HISTORY 32

typedef struct {
    char path[MAX_FILE_PATH];
    char buffer[MAX_READ_BUFFER];
    int bytes_read;
    long read_count;
    size_t total_bytes_read;
    time_t last_read;
    char history[MAX_READ_HISTORY][MAX_FILE_PATH];
    int history_count;
} ReadState;

void read_init(void* state);
void read_run(void* state);
void read_cleanup(void* state);

/* Reads the whole file exactly: a file that does not fit
 * the buffer, an over-long path, or a full history with a
 * new path rejects (-1) with state untouched instead of
 * silently truncating. Returns bytes read on success. */
int read_file(ReadState* r, const char* path);
const char* read_get_buffer(ReadState* r);
int read_get_bytes(ReadState* r);
int read_has_file(ReadState* r);
/* Appends exactly; empty/over-long/duplicate paths and a
 * full history are a no-op, never a truncated entry. */
void read_add_to_history(ReadState* r, const char* path);

/* Binary MSG_NOTIFY payload for read_handle_message: one
 * producer-reported completed read. The buffer content is
 * not carried, so it is cleared (unreported), not stale. */
typedef struct {
    char path[128];           /* nonempty, zero-padded */
    int32_t bytes_read;       /* 0..MAX_READ_BUFFER-1 */
    int32_t read_count;       /* >= 1 */
    int64_t total_bytes_read; /* >= bytes_read */
    int64_t last_read;        /* >= 0, producer-reported seconds */
} ReadReportMsg;

/* Real handler (dummy-handler tranche 17): MSG_NOTIFY
 * ReadReportMsg records the producer-reported read exactly
 * and reads nothing. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int read_handle_message(const Message* msg);

ReadState* read_module_state(void);
Module* read_module(void);

#endif
