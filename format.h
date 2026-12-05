#ifndef FORMAT_H
#define FORMAT_H

#include "module.h"
#include <stddef.h>

#ifdef __GNUC__
#define PRINTF_LIKE(fmt_arg, first_vararg) __attribute__((format(printf, fmt_arg, first_vararg)))
#else
#define PRINTF_LIKE(fmt_arg, first_vararg)
#endif

typedef struct {
    int format_count;
    int warning_count;
    char last_fmt[128];
} FormatState;

#ifdef __GNUC__
int PRINTF_LIKE(2, 3) format_log(FormatState* fs, const char* fmt, ...);
int format_snprintf(FormatState* fs, char* buf, size_t size, const char* fmt, ...);
#endif

void format_init(void* state);
void format_run(void* state);
void format_cleanup(void* state);

FormatState* format_module_state(void);
Module* format_module(void);

#endif
