#ifndef WARNING_H
#define WARNING_H

#include "module.h"
#include <time.h>

#define MAX_WARNING_LEN 128
#define WARNING_LEVEL_LOW 1
#define WARNING_LEVEL_MEDIUM 2
#define WARNING_LEVEL_HIGH 3
#define WARNING_LEVEL_CRITICAL 4

typedef struct {
    char message[MAX_WARNING_LEN];
    int level;
    time_t issued;
} Warning;

typedef struct {
    Warning current;
    int has_warning;
    int warning_level;
    time_t last_warning;
    int warnings_issued;
} WarningState;

void warning_init(void* state);
void warning_run(void* state);
void warning_cleanup(void* state);

int warning_issue(WarningState* w, const char* message, int level);
void warning_clear(WarningState* w);
int warning_get_level(WarningState* w);
const char* warning_get_message(WarningState* w);

WarningState* warning_module_state(void);
Module* warning_module(void);

#endif
