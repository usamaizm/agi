#ifndef COMPOUND_H
#define COMPOUND_H

#include "module.h"
#include "port.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define COMPOUND_STR_MAX 64

typedef enum {
    COMPOUND_NONE = 0,
    COMPOUND_INT,
    COMPOUND_FLOAT,
    COMPOUND_STR
} CompoundType;

typedef struct {
    CompoundType type;
    union {
        int i;
        float f;
        char s[COMPOUND_STR_MAX];
    } data;
} Compound;

typedef struct {
    Compound current;
    int compound_count;
    CompoundType last_type;
} CompoundState;

#ifndef container_of
#define container_of(ptr, type, member) \
    ((type*)((char*)(ptr) - offsetof(type, member)))
#endif

void compound_init(void* state);
void compound_run(void* state);
void compound_cleanup(void* state);

/* Make records the value exactly (a NULL state constructs
 * without recording). A non-finite float or an empty,
 * NULL, or oversize string is refused: the returned
 * compound is COMPOUND_NONE and state is untouched, never
 * truncated. Getters return the value only for its own
 * type; any other type yields 0 / 0.0f / NULL /
 * COMPOUND_NONE instead of reinterpreting the union. */
Compound compound_make_int(CompoundState* cs, int val);
Compound compound_make_float(CompoundState* cs, float val);
Compound compound_make_str(CompoundState* cs, const char* str);
int compound_get_int(CompoundState* cs);
float compound_get_float(CompoundState* cs);
const char* compound_get_str(CompoundState* cs);
CompoundType compound_get_type(CompoundState* cs);

/* Binary MSG_NOTIFY payload: one producer-reported
 * compound recorded as current with the producer-reported
 * total; nothing is compounded by message beyond the
 * record. Type in range (never COMPOUND_NONE), the unused
 * value fields zero/empty, a string nonempty zero-padded,
 * a float finite, compound_count >= 1. */
typedef struct {
    int32_t type;
    int32_t value_int;
    float value_float;
    char value_str[COMPOUND_STR_MAX]; /* zero-padded */
    int32_t compound_count;
} CompoundReportMsg;

/* Real handler (dummy-handler tranche 33): MSG_NOTIFY
 * CompoundReportMsg records the producer-reported compound
 * exactly. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int compound_handle_message(const Message* msg);

CompoundState* compound_module_state(void);
Module* compound_module(void);

#endif
