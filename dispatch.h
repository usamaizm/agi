#ifndef DISPATCH_H
#define DISPATCH_H

#include "module.h"
#include "port.h"
#include <stdint.h>

#define DISPATCH_TABLE_SIZE 32
#define DISPATCH_PORT_MAX 32

typedef enum {
    DISPATCH_INT,
    DISPATCH_FLOAT,
    DISPATCH_STRING,
    DISPATCH_BINARY,
    DISPATCH_CUSTOM
} DispatchType;

typedef int (*DispatchHandler)(int type, void* data, int size, void* user_data);

typedef struct {
    int type;
    char port[DISPATCH_PORT_MAX];
    /* NULL = producer-reported entry, not callable;
     * function pointers never travel by message. */
    DispatchHandler handler;
} DispatchEntry;

typedef struct {
    DispatchEntry entries[DISPATCH_TABLE_SIZE];
    int entry_count;
    int dispatched_count;
    int last_type;
} DispatchState;

void dispatch_init(void* state);
void dispatch_run(void* state);
void dispatch_cleanup(void* state);

/* Registers exactly: type must be a DispatchType, port
 * nonempty and fitting (never truncated into a collision),
 * handler non-NULL. A duplicate (type, port) rejects,
 * except completing a producer-reported entry whose
 * handler is still NULL. A full table rejects. */
int dispatch_register(DispatchState* ds, int type, const char* port, DispatchHandler handler);
/* Routes only to a callable entry; unknown or
 * reported-but-uncallable entries reject (-1) uncounted.
 * dispatched_count counts deliveries to a real handler. */
int dispatch_route(DispatchState* ds, int type, const char* port, void* data, int size, void* user_data);

int dispatch_int(DispatchState* ds, const char* port, int val);
int dispatch_float(DispatchState* ds, const char* port, float val);
int dispatch_str(DispatchState* ds, const char* port, char* str);

#define DISPATCH(ds, port, val) _Generic((val), \
    int: dispatch_int, \
    float: dispatch_float, \
    char*: dispatch_str \
)(ds, port, val)

/* Binary MSG_NOTIFY payload for dispatch_handle_message:
 * one producer-reported dispatch entry, appended exactly
 * with no handler (not callable until dispatch_register
 * completes it); nothing is dispatched by message and
 * the counters are untouched. */
typedef struct {
    int32_t type;                 /* a DispatchType value */
    char port[DISPATCH_PORT_MAX]; /* nonempty, zero-padded */
} DispatchReportMsg;

/* Real handler (dummy-handler tranche 25): MSG_NOTIFY
 * DispatchReportMsg appends the producer-reported entry
 * exactly; a duplicate (type, port) and a full table
 * reject. Unknown types and malformed payloads reject
 * (-1) with state untouched. */
int dispatch_handle_message(const Message* msg);

DispatchState* dispatch_module_state(void);
Module* dispatch_module(void);

#endif
