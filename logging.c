#include "logging.h"
#include <stdarg.h>
#include <string.h>
#include <time.h>

static LoggingState g_logging_state = {0};

static int logging_level_valid(int level) {
    return level >= LOG_DEBUG && level <= LOG_FATAL;
}

void logging_init_module(void* state) {
    (void)state;
    logging_init(&g_logging_state);
}

void logging_run_module(void* state) {
    /* Logging is observational; diagnostic volume is not a reward event. */
    (void)state;
}

void logging_cleanup_module(void* state) {
    (void)state;
}

void logging_init(LoggingState* ls) {
    if (!ls) return;
    ls->min_level = LOG_DEBUG;
    ls->output_target = stderr;   /* logs are diagnostics, not program output */
    ls->written_count = 0;
    ls->buffer_size = 4096;
}

void logging_set_level(LoggingState* ls, int level) {
    if (!ls || !logging_level_valid(level)) return;
    ls->min_level = level;
}

static const char* level_string(int level) {
    switch (level) {
        case LOG_DEBUG: return "DEBUG";
        case LOG_INFO:  return "INFO";
        case LOG_WARN:  return "WARN";
        case LOG_ERROR: return "ERROR";
        case LOG_FATAL: return "FATAL";
        default:        return "UNKNOWN";
    }
}

void logging_log(int level, const char* file, int line, const char* func, const char* fmt, ...) {
    if (!logging_level_valid(level) || !file || !func || !fmt) return;
    if (level < g_logging_state.min_level) return;
    if (!g_logging_state.output_target) g_logging_state.output_target = stderr;

    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char timebuf[32] = {0};
    if (tm_info) {
        strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);
    }

    char prefix[512];
    snprintf(prefix, sizeof(prefix), "[%s] [%s] %s:%d (%s): ",
             timebuf, level_string(level), file, line, func);

    fprintf(g_logging_state.output_target, "%s", prefix);

    va_list args;
    va_start(args, fmt);
    vfprintf(g_logging_state.output_target, fmt, args);
    va_end(args);

    fprintf(g_logging_state.output_target, "\n");
    fflush(g_logging_state.output_target);
    g_logging_state.written_count++;
}

int logging_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(LoggingLevelMsg)) {
        return -1;
    }
    LoggingLevelMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!logging_level_valid(payload.min_level)) return -1;
    g_logging_state.min_level = payload.min_level;
    return 0;
}

LoggingState* logging_module_state(void) {
    return &g_logging_state;
}

Module* logging_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "logging", &g_logging_state, logging_init_module, logging_run_module, logging_cleanup_module);
    }
    return &m;
}
