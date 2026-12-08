#include "format.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "context.h"

#ifdef __GNUC__

int format_log(FormatState* fs, const char* fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (fs) {
        fs->format_count++;
        if (ret < 0 || (size_t)ret >= sizeof(buf)) {
            fs->warning_count++;
        }
        strncpy(fs->last_fmt, fmt, sizeof(fs->last_fmt) - 1);
        fs->last_fmt[sizeof(fs->last_fmt) - 1] = '\0';
    }
    return ret;
}

int format_snprintf(FormatState* fs, char* buf, size_t size, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, size, fmt, args);
    va_end(args);
    if (fs) {
        fs->format_count++;
        if (ret < 0 || (size_t)ret >= size) {
            fs->warning_count++;
        }
        strncpy(fs->last_fmt, fmt, sizeof(fs->last_fmt) - 1);
        fs->last_fmt[sizeof(fs->last_fmt) - 1] = '\0';
    }
    return ret;
}

#endif

void format_init(void* state) {
    (void)state;
}

void format_run(void* state) {
    FormatState* fs = (FormatState*)state;
    if (!fs) return;
    if (fs->format_count > 0) {
        context_add_reward(0.1f, 0);
    }
}

void format_cleanup(void* state) {
    (void)state;
}

static FormatState format_state = {0};

FormatState* format_module_state(void) {
    return &format_state;
}

Module* format_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "format", &format_state, format_init, format_run, format_cleanup);
    }
    return &m;
}
