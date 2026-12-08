#ifndef LOG_H
#define LOG_H

#include "module.h"
#include <stdbool.h>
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

void log_write(LogState* ls, LogLevel level, const char* msg);
void log_clear(LogState* ls);
const char* log_get(LogState* ls);
LogLevel log_get_level(LogState* ls);
const char* log_level_name(LogLevel level);

LogState* log_module_state(void);
Module* log_module(void);

#endif
