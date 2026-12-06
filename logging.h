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
void logging_set_level(LoggingState* ls, int level);
void logging_log(int level, const char* file, int line, const char* func, const char* fmt, ...);

#define LOG(level, fmt, ...) logging_log(level, __FILE__, __LINE__, __func__, fmt, ##__VA_ARGS__)

void logging_init_module(void* state);
void logging_run_module(void* state);
void logging_cleanup_module(void* state);

LoggingState* logging_module_state(void);
Module* logging_module(void);

#endif
