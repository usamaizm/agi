#ifndef NUMBERS_H
#define NUMBERS_H

#include "module.h"
#include "port.h"

#define MAX_NUMBERS 64

typedef struct {
    float values[MAX_NUMBERS];
    int count;
    float total;
    char last_op[16];
} NumbersState;

void numbers_init(void* state);
void numbers_run(void* state);
void numbers_cleanup(void* state);

/* Only finite values are appended, and only while the
 * exact total stays finite; a full table rejects.
 * avg/min/max of an empty table and an out-of-range
 * get return NAN (unreported), never an invented 0. */
int numbers_add(NumbersState* ns, float val);
float numbers_get(NumbersState* ns, int index);
float numbers_sum(NumbersState* ns);
float numbers_avg(NumbersState* ns);
float numbers_min(NumbersState* ns);
float numbers_max(NumbersState* ns);
void numbers_clear(NumbersState* ns);

/* Binary MSG_NOTIFY payload for numbers_handle_message:
 * one producer-reported value to append exactly. */
typedef struct {
    float value; /* finite */
} NumbersAppendMsg;

/* Real handler (dummy-handler tranche 16): MSG_NOTIFY
 * NumbersAppendMsg appends one producer-reported value
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int numbers_handle_message(const Message* msg);

NumbersState* numbers_module_state(void);
Module* numbers_module(void);

#endif
