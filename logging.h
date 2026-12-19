#ifndef LOGGING_H
#define LOGGING_H

/*
 * logging.h — leveled diagnostics to stderr.
 *
 * LOG(level, fmt, ...) is the plumbing-diagnostics path (router
 * denials, reactor restarts). Diagnostics go to stderr, never
 * stdout: stdout is program output. New plumbing code logs
 * through here instead of fprintf.
 */

#include "module.h"
#include "port.h"
#include <stdio.h>

#define LOG_DEBUG   0
#define LOG_INFO    1
#define LOG_WARN    2
#define LOG_ERROR   3
#define LOG_FATAL   4

typedef struct {
    int min_level;
    FILE* output_target;
    int written_count;
    int buffer_size;
} LoggingState;

void logging_init(LoggingState* ls);
/* Set the minimum emitted level exactly (LOG_DEBUG..LOG_FATAL).
 * Out-of-range levels leave state untouched: an invented level
 * must not silently silence or flood diagnostics. */
void logging_set_level(LoggingState* ls, int level);
void logging_log(int level, const char* file, int line, const char* func, const char* fmt, ...);

#define LOG(level, fmt, ...) logging_log(level, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

/* Binary MSG_NOTIFY payload for logging_handle_message. */
typedef struct {
    int min_level; /* LOG_DEBUG..LOG_FATAL, as reported */
} LoggingLevelMsg;

/* Real handler (dummy-handler tranche 10): MSG_NOTIFY
 * LoggingLevelMsg sets the minimum level exactly and writes
 * nothing — no diagnostic line is fabricated by message, and
 * written_count is untouched. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int logging_handle_message(const Message* msg);

void logging_init_module(void* state);
void logging_run_module(void* state);
void logging_cleanup_module(void* state);

LoggingState* logging_module_state(void);
Module* logging_module(void);

#endif
