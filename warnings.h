#ifndef WARNINGS_H
#define WARNINGS_H

#include "module.h"
#include <time.h>

#define MAX_WARNINGS 64
#define MAX_WARN_MSG_LEN 128

typedef struct {
    char message[MAX_WARN_MSG_LEN];
    int level;
    char source[32];
    time_t timestamp;
    int acknowledged;
} WarningEntry;

typedef struct {
    WarningEntry entries[MAX_WARNINGS];
    int entry_count;
    int head;
    int active_warnings;
    int highest_level;
} WarningsState;

void warnings_init(void* state);
void warnings_run(void* state);
void warnings_cleanup(void* state);

int warnings_push(WarningsState* w, const char* message, int level, const char* source);
int warnings_acknowledge(WarningsState* w, int index);
void warnings_clear_all(WarningsState* w);
int warnings_count(WarningsState* w);
const WarningEntry* warnings_get(WarningsState* w, int index);

WarningsState* warnings_module_state(void);
Module* warnings_module(void);

#endif
