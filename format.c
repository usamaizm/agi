#include "format.h"
#include "memory_safety.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static FormatState format_state = {0};

static int format_padded_fmt(const char* field, size_t size,
                             int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

#ifdef __GNUC__

static void format_record(FormatState* fs, const char* fmt,
                          int ret, size_t size) {
    if (!fs) return;
    if (fs->format_count >= 0 && fs->format_count < INT_MAX) {
        fs->format_count++;
    }
    if ((ret < 0 || (size_t)ret >= size) &&
        fs->warning_count >= 0 && fs->warning_count < INT_MAX) {
        fs->warning_count++;
    }
    memset(fs->last_fmt, 0, sizeof(fs->last_fmt));
    if (strlen(fmt) < sizeof(fs->last_fmt)) {
        safe_strcpy(fs->last_fmt, fmt, sizeof(fs->last_fmt));
    }
}

int format_log(FormatState* fs, const char* fmt, ...) {
    if (!fmt) return -1;
    char buf[256];
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    format_record(fs, fmt, ret, sizeof(buf));
    return ret;
}

int format_snprintf(FormatState* fs, char* buf, size_t size,
                    const char* fmt, ...) {
    if (!fmt || (!buf && size > 0)) return -1;
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf, size, fmt, args);
    va_end(args);
    format_record(fs, fmt, ret, size);
    return ret;
}

#endif

void format_init(void* state) {
    if (state) memset(state, 0, sizeof(FormatState));
}

void format_run(void* state) {
    /* Ticking formats nothing. */
    (void)state;
}

void format_cleanup(void* state) {
    format_init(state);
}

int format_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(FormatReportMsg)) {
        return -1;
    }
    FormatReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.format_count < 0 || payload.warning_count < 0 ||
        payload.warning_count > payload.format_count ||
        !format_padded_fmt(payload.last_fmt,
                           sizeof(payload.last_fmt), 1) ||
        (payload.format_count == 0 &&
         payload.last_fmt[0] != '\0')) {
        return -1;
    }
    memset(&format_state, 0, sizeof(format_state));
    format_state.format_count = payload.format_count;
    format_state.warning_count = payload.warning_count;
    memcpy(format_state.last_fmt, payload.last_fmt,
           sizeof(format_state.last_fmt));
    return 0;
}

FormatState* format_module_state(void) {
    return &format_state;
}

Module* format_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "format", &format_state, format_init,
                      format_run, format_cleanup);
    }
    return &m;
}
