/*
 * log.c — the latest single log entry, exact. Invalid levels
 * and over-long entries reject instead of truncating or
 * clamping into a different record; an unreported entry has
 * timestamp 0, not an invented event time.
 */
#include "log.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static LogState log_state = {0};

static int log_level_valid(LogLevel level) {
    return level == LOG_LEVEL_INFO || level == LOG_LEVEL_WARN ||
           level == LOG_LEVEL_ERROR || level == LOG_LEVEL_DEBUG;
}

void log_init(void* state) {
    LogState* ls = (LogState*)state;
    if (!ls) return;
    memset(ls, 0, sizeof(LogState));
    ls->level = LOG_LEVEL_INFO;
    ls->active = true;
    ls->timestamp = 0; /* no entry reported yet */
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
    if (!ls || !msg || !msg[0] || !log_level_valid(level) ||
        strlen(msg) >= sizeof(ls->entry)) {
        return;
    }
    memset(ls->entry, 0, sizeof(ls->entry));
    memcpy(ls->entry, msg, strlen(msg));
    ls->level = level;
    ls->timestamp = time(NULL);
    ls->active = true;
}

void log_clear(LogState* ls) {
    if (ls) {
        memset(ls->entry, 0, sizeof(ls->entry));
        ls->level = LOG_LEVEL_INFO;
        ls->timestamp = 0;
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

static int log_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int log_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY || msg->size != sizeof(LogMsg)) {
        return -1;
    }
    LogMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!log_level_valid((LogLevel)payload.level) ||
        payload.timestamp < 0 ||
        !log_padded_field(payload.entry, sizeof(payload.entry))) {
        return -1;
    }
    memset(log_state.entry, 0, sizeof(log_state.entry));
    memcpy(log_state.entry, payload.entry, strlen(payload.entry));
    log_state.level = (LogLevel)payload.level;
    log_state.timestamp = (time_t)payload.timestamp;
    log_state.active = true;
    return 0;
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
