#ifndef LOGS_H
#define LOGS_H

#include "module.h"
#include <stdbool.h>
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

void logs_add(LogsState* ls, LogsLevel level, const char* msg);
const LogEntry* logs_get(LogsState* ls, int index);
int logs_count(LogsState* ls);
void logs_clear(LogsState* ls);
const char* logs_level_name(LogsLevel level);

LogsState* logs_module_state(void);
Module* logs_module(void);

#endif
