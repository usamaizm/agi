#include "log.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static LogState log_state = {0};

void log_init(void* state) {
    LogState* ls = (LogState*)state;
    ls->level = LOG_LEVEL_INFO;
    ls->active = true;
    ls->timestamp = time(NULL);
    ls->entry[0] = '\0';
}

void log_run(void* state) {
    /* Logging is observational; storing a log entry is not a reward event. */
    (void)state;
}

void log_cleanup(void* state) {
    LogState* ls = (LogState*)state;
    if (ls && ls->entry[0]) {
        printf("[Log] Last entry [%s]: %s\n", log_level_name(ls->level), ls->entry);
    }
}

void log_write(LogState* ls, LogLevel level, const char* msg) {
    if (!ls || !msg) return;
    ls->level = level;
    strncpy(ls->entry, msg, LOG_ENTRY_MAX - 1);
    ls->entry[LOG_ENTRY_MAX - 1] = '\0';
    ls->timestamp = time(NULL);
}

void log_clear(LogState* ls) {
    if (ls) {
        ls->entry[0] = '\0';
        ls->level = LOG_LEVEL_INFO;
    }
}

const char* log_get(LogState* ls) {
    return ls ? ls->entry : "";
}

LogLevel log_get_level(LogState* ls) {
    return ls ? ls->level : LOG_LEVEL_INFO;
}

const char* log_level_name(LogLevel level) {
    switch (level) {
        case LOG_LEVEL_INFO: return "INFO";
        case LOG_LEVEL_WARN: return "WARN";
        case LOG_LEVEL_ERROR: return "ERROR";
        case LOG_LEVEL_DEBUG: return "DEBUG";
        default: return "UNKNOWN";
    }
}

LogState* log_module_state(void) {
    return &log_state;
}

Module* log_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "log", &log_state,
                     log_init, log_run, log_cleanup);
    }
    return &m;
}
