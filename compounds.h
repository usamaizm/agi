#ifndef COMPOUNDS_H
#define COMPOUNDS_H

#include "compound.h"
#include <stdint.h>

#define MAX_COMPOUNDS 32
#define COMPOUNDS_NAME_MAX 32

typedef struct {
    char name[COMPOUNDS_NAME_MAX];
    Compound compound;
} NamedCompound;

/* last_access is the index last added or gotten, or -1
 * when nothing has been accessed or the accessed entry
 * was removed. */
typedef struct {
    NamedCompound table[MAX_COMPOUNDS];
    int count;
    int last_access;
} CompoundsState;

void compounds_init(void* state);
void compounds_run(void* state);
void compounds_cleanup(void* state);

/* Add records the named compound exactly, replacing an
 * existing entry of the same name in place; an empty or
 * oversize name or string, a non-finite float, and a full
 * table reject (-1) with state untouched, never
 * truncating into a collision. Remove shifts entries
 * down, clears the vacated slot, and keeps last_access
 * exact. */
int compounds_add(CompoundsState* cs, const char* name, int val);
int compounds_add_float(CompoundsState* cs, const char* name, float val);
int compounds_add_str(CompoundsState* cs, const char* name, const char* str);
Compound* compounds_get(CompoundsState* cs, const char* name);
int compounds_remove(CompoundsState* cs, const char* name);
void compounds_clear(CompoundsState* cs);

/* Binary MSG_NOTIFY payload: one producer-reported named
 * compound, appended exactly; nothing is compounded by
 * message beyond the record. Name nonempty zero-padded,
 * type in range (never COMPOUND_NONE), the unused value
 * fields zero/empty, a string nonempty zero-padded, a
 * float finite. A duplicate name rejects. */
typedef struct {
    char name[COMPOUNDS_NAME_MAX]; /* zero-padded */
    int32_t type;
    int32_t value_int;
    float value_float;
    char value_str[COMPOUND_STR_MAX]; /* zero-padded */
} CompoundsReportMsg;

/* Real handler (dummy-handler tranche 33): MSG_NOTIFY
 * CompoundsReportMsg appends the producer-reported named
 * compound exactly. Unknown types and malformed payloads
 * reject (-1) with state untouched. */
int compounds_handle_message(const Message* msg);

CompoundsState* compounds_module_state(void);
Module* compounds_module(void);

#endif
