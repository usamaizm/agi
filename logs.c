/*
 * logs.c — bounded log entries, exact and chronological.
 * A full table rejects instead of silently evicting the
 * oldest entry; over-long text rejects instead of truncating.
 */
#include "logs.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static LogsState logs_state = {0};

static int logs_level_valid(LogsLevel level) {
    return level == LOGS_LEVEL_INFO || level == LOGS_LEVEL_WARN ||
           level == LOGS_LEVEL_ERROR || level == LOGS_LEVEL_DEBUG;
}

void logs_init(void* state) {
    LogsState* ls = (LogsState*)state;
    if (!ls) return;
    memset(ls, 0, sizeof(LogsState));
}

void logs_run(void* state) {
    /* Recording log entries is not evidence of task success or reward. */
    (void)state;
}

void logs_cleanup(void* state) {
    LogsState* ls = (LogsState*)state;
    if (ls) {
        printf("[Logs] Total log entries: %d\n", ls->count);
    }
}

static int logs_append(LogsState* ls, LogsLevel level,
                       const char* msg, time_t timestamp) {
    if (!ls || !msg || !msg[0] || !logs_level_valid(level) ||
        strlen(msg) >= LOG_MSG_SIZE ||
        ls->count >= MAX_LOG_ENTRIES) {
        return -1;
    }
    LogEntry* e = &ls->entries[ls->count];
    memset(e, 0, sizeof(LogEntry));
    memcpy(e->message, msg, strlen(msg));
    e->level = level;
    e->timestamp = timestamp;
    ls->count++;
    ls->head = ls->count % MAX_LOG_ENTRIES;
    return 0;
}

void logs_add(LogsState* ls, LogsLevel level, const char* msg) {
    (void)logs_append(ls, level, msg, time(NULL));
}

const LogEntry* logs_get(LogsState* ls, int index) {
    if (!ls || index < 0 || index >= ls->count) return NULL;
    /* Entries append in order and never evict, so slot order is
     * chronological order. */
    return &ls->entries[index];
}

int logs_count(LogsState* ls) {
    return ls ? ls->count : 0;
}

void logs_clear(LogsState* ls) {
    if (ls) {
        memset(ls, 0, sizeof(LogsState));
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

static int logs_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int logs_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY || msg->size != sizeof(LogsMsg)) {
        return -1;
    }
    LogsMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!logs_level_valid((LogsLevel)payload.level) ||
        payload.timestamp < 0 ||
        !logs_padded_field(payload.message, sizeof(payload.message))) {
        return -1;
    }
    return logs_append(&logs_state, (LogsLevel)payload.level,
                       payload.message, (time_t)payload.timestamp);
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
