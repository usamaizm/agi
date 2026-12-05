#include "logs.h"
#include "context.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static LogsState logs_state = {0};

void logs_init(void* state) {
    LogsState* ls = (LogsState*)state;
    ls->count = 0;
    ls->head = 0;
}

void logs_run(void* state) {
    LogsState* ls = (LogsState*)state;
    SystemContext* ctx = agi_context();
    if (!ls || !ctx) return;
    if (ls->count > 0 && rand() % 100 < 5) {
        emit_action(ctx, ACTION_REWARD, 0.01f, 0);
    }
}

void logs_cleanup(void* state) {
    LogsState* ls = (LogsState*)state;
    if (ls) {
        printf("[Logs] Total log entries: %d\n", ls->count);
    }
}

void logs_add(LogsState* ls, LogsLevel level, const char* msg) {
    if (!ls || !msg) return;
    LogEntry* e = &ls->entries[ls->head];
    e->level = level;
    strncpy(e->message, msg, LOG_MSG_SIZE - 1);
    e->message[LOG_MSG_SIZE - 1] = '\0';
    e->timestamp = time(NULL);
    ls->head = (ls->head + 1) % MAX_LOG_ENTRIES;
    if (ls->count < MAX_LOG_ENTRIES) ls->count++;
}

const LogEntry* logs_get(LogsState* ls, int index) {
    if (!ls || index < 0 || index >= ls->count) return NULL;
    return &ls->entries[index];
}

int logs_count(LogsState* ls) {
    return ls ? ls->count : 0;
}

void logs_clear(LogsState* ls) {
    if (ls) {
        ls->count = 0;
        ls->head = 0;
    }
}

const char* logs_level_name(LogsLevel level) {
    switch (level) {
        case LOGS_LEVEL_INFO: return "INFO";
        case LOGS_LEVEL_WARN: return "WARN";
        case LOGS_LEVEL_ERROR: return "ERROR";
        case LOGS_LEVEL_DEBUG: return "DEBUG";
        default: return "UNKNOWN";
    }
}

LogsState* logs_module_state(void) {
    return &logs_state;
}

Module* logs_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "logs", &logs_state,
                     logs_init, logs_run, logs_cleanup);
    }
    return &m;
}
