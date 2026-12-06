#include "logging.h"
#include "context.h"
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static LoggingState g_logging_state = {0};

void logging_init_module(void* state) {
    (void)state;
    logging_init(&g_logging_state);
}

void logging_run_module(void* state) {
    LoggingState* ls = (LoggingState*)state;
    SystemContext* ctx = agi_context();
    if (!ls || !ctx) return;
    if (ls->written_count > 0 && rand() % 100 < 5) {
        emit_action(ctx, ACTION_REWARD, 0.01f, 0);
    }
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
    if (!ls) return;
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
    if (level < g_logging_state.min_level) return;
    if (!g_logging_state.output_target) g_logging_state.output_target = stderr;

    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char timebuf[32];
    strftime(timebuf, sizeof(timebuf), "%Y-%m-%d %H:%M:%S", tm_info);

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
