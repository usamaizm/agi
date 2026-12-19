#ifndef CONSTS_H
#define CONSTS_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define MAX_CONSTANTS 32
#define CONSTS_NAME_MAX 32

#define CONSTS_TYPE_INT 0
#define CONSTS_TYPE_FLOAT 1

typedef struct {
    char name[CONSTS_NAME_MAX];
    int type;
    union {
        int i;
        float f;
    } value;
} Constant;

typedef struct {
    Constant entries[MAX_CONSTANTS];
    int count;
} ConstsState;

void consts_init(void* state);
void consts_run(void* state);
void consts_cleanup(void* state);

/* Define records one constant exactly: nonempty name,
 * never truncated, duplicates and non-finite floats
 * record nothing. Getters reject NULL outputs and type
 * mismatches. List prints nothing. */
void consts_define_int(ConstsState* cs, const char* name, int value);
void consts_define_float(ConstsState* cs, const char* name, float value);
int consts_get_int(ConstsState* cs, const char* name, int* out);
int consts_get_float(ConstsState* cs, const char* name, float* out);
void consts_list(ConstsState* cs);

/* Binary MSG_NOTIFY payload: one producer-reported
 * constant, appended exactly; nothing is defined by
 * message beyond the record. Name nonempty zero-padded,
 * type in range, the unused value field zero, a float
 * value finite. A duplicate name rejects. */
typedef struct {
    char name[CONSTS_NAME_MAX]; /* zero-padded */
    int32_t type;
    int32_t value_int;
    float value_float;
} ConstsReportMsg;

/* Real handler (dummy-handler tranche 33): MSG_NOTIFY
 * ConstsReportMsg appends the producer-reported constant
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int consts_handle_message(const Message* msg);

ConstsState* consts_module_state(void);
Module* consts_module(void);

#endif
