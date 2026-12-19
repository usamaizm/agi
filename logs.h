#ifndef LOGS_H
#define LOGS_H

#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define MAX_LOG_ENTRIES 128
#define LOG_MSG_SIZE 128

typedef enum {
    LOGS_LEVEL_INFO,
    LOGS_LEVEL_WARN,
    LOGS_LEVEL_ERROR,
    LOGS_LEVEL_DEBUG
} LogsLevel;

typedef struct {
    char message[LOG_MSG_SIZE];
    LogsLevel level;
    time_t timestamp;
} LogEntry;

typedef struct {
    LogEntry entries[MAX_LOG_ENTRIES];
    int count;
    int head;
} LogsState;

void logs_init(void* state);
void logs_run(void* state);
void logs_cleanup(void* state);

/* Append one entry exactly. An invalid level, empty or
 * over-long text, or a full table leaves state untouched:
 * entries are never truncated and the oldest entry is never
 * silently evicted. */
void logs_add(LogsState* ls, LogsLevel level, const char* msg);
/* Chronological access: index 0 is the oldest recorded entry. */
const LogEntry* logs_get(LogsState* ls, int index);
int logs_count(LogsState* ls);
void logs_clear(LogsState* ls);
const char* logs_level_name(LogsLevel level);

/* Binary MSG_NOTIFY payload for logs_handle_message. */
typedef struct {
    char message[LOG_MSG_SIZE]; /* nonempty, zero-padded */
    int level;                  /* LogsLevel, as reported */
    int64_t timestamp;          /* >= 0, producer-reported seconds */
} LogsMsg;

/* Real handler (dummy-handler tranche 10): MSG_NOTIFY LogsMsg
 * appends the entry exactly; a full table rejects. Unknown
 * types and malformed payloads reject (-1) with state
 * untouched. */
int logs_handle_message(const Message* msg);

LogsState* logs_module_state(void);
Module* logs_module(void);

#endif
