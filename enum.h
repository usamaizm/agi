#ifndef ENUM_H
#define ENUM_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define ENUM_MAX_ENTRIES 32
#define ENUM_NAME_MAX 32

typedef struct {
    char name[ENUM_NAME_MAX];
    int value;
} EnumEntry;

typedef struct {
    EnumEntry entries[ENUM_MAX_ENTRIES];
    int count;
    int last_lookup;
} EnumState;

void enum_init(void* state);
void enum_run(void* state);
void enum_cleanup(void* state);

/* Registers exactly: an empty or over-long name (never
 * truncated into a collision), a duplicate name, and a
 * full table are no-ops instead of silently shadowing.
 * Duplicate values are aliases and are allowed. */
void enum_register(EnumState* es, const char* name, int value);
/* Exact-name lookup; a miss records last_lookup -1 instead
 * of leaving a stale hit. Returns the value or -1. */
int enum_lookup(EnumState* es, const char* name);
/* First name registered for value, written only when it
 * fits out whole; a too-small buffer is left untouched. */
int enum_reverse(EnumState* es, int value, char* out, int max);
int enum_count(EnumState* es);

/* Binary MSG_NOTIFY payload for enum_handle_message: one
 * producer-reported enum entry, appended exactly. */
typedef struct {
    char name[ENUM_NAME_MAX]; /* nonempty, zero-padded */
    int32_t value;            /* as reported */
} EnumReportMsg;

/* Real handler (dummy-handler tranche 26): MSG_NOTIFY
 * EnumReportMsg appends the producer-reported entry
 * exactly; a duplicate name and a full table reject.
 * Unknown types and malformed payloads reject (-1) with
 * state untouched. */
int enum_handle_message(const Message* msg);

EnumState* enum_module_state(void);
Module* enum_module(void);

#endif
