#ifndef WARNINGS_H
#define WARNINGS_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Append one warning exactly, unacknowledged; returns its
 * index or -1. Empty/over-long text, an over-long source, a
 * level below 1, or a full table rejects with state untouched.
 * highest_level is exact on push and acknowledge, not only
 * after a tick. */
int warnings_push(WarningsState* w, const char* message, int level, const char* source);
int warnings_acknowledge(WarningsState* w, int index);
void warnings_clear_all(WarningsState* w);
int warnings_count(WarningsState* w);
const WarningEntry* warnings_get(WarningsState* w, int index);

/* Binary MSG_NOTIFY payload for warnings_handle_message. */
typedef struct {
    char message[MAX_WARN_MSG_LEN]; /* nonempty, zero-padded */
    char source[32];                /* nonempty, zero-padded */
    int level;                      /* >= 1, as reported */
    int64_t timestamp;              /* >= 0, producer-reported seconds */
} WarningMsg;

/* Real handler (dummy-handler tranche 10): MSG_NOTIFY
 * WarningMsg appends the warning exactly and unacknowledged —
 * nothing is acknowledged by message. Unknown types and
 * malformed payloads reject (-1) with state untouched. */
int warnings_handle_message(const Message* msg);

WarningsState* warnings_module_state(void);
Module* warnings_module(void);

#endif
