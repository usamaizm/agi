#ifndef LOG_H
#define LOG_H

#include "module.h"
#include "port.h"
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#define LOG_ENTRY_MAX 256

typedef enum {
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_DEBUG
} LogLevel;

typedef struct {
    char entry[LOG_ENTRY_MAX];
    LogLevel level;
    time_t timestamp;
    bool active;
} LogState;

void log_init(void* state);
void log_run(void* state);
void log_cleanup(void* state);

/* Record one entry exactly. An invalid level, empty text, or
 * over-long text leaves state untouched (never truncated into
 * a different entry, never clamped to a different level). */
void log_write(LogState* ls, LogLevel level, const char* msg);
void log_clear(LogState* ls);
const char* log_get(LogState* ls);
LogLevel log_get_level(LogState* ls);
const char* log_level_name(LogLevel level);

/* Binary MSG_NOTIFY payload for log_handle_message. */
typedef struct {
    char entry[240];     /* nonempty, zero-padded */
    int level;           /* LogLevel, as reported */
    int64_t timestamp;   /* >= 0, producer-reported seconds */
} LogMsg;

/* Real handler (dummy-handler tranche 10): MSG_NOTIFY LogMsg
 * records the entry, level, and producer timestamp exactly.
 * Unknown types and malformed payloads reject (-1) with state
 * untouched. */
int log_handle_message(const Message* msg);

LogState* log_module_state(void);
Module* log_module(void);

#endif
