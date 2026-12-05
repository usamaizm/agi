#ifndef DISPATCH_H
#define DISPATCH_H

#include "module.h"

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

int dispatch_register(DispatchState* ds, int type, const char* port, DispatchHandler handler);
int dispatch_route(DispatchState* ds, int type, const char* port, void* data, int size, void* user_data);

int dispatch_int(DispatchState* ds, const char* port, int val);
int dispatch_float(DispatchState* ds, const char* port, float val);
int dispatch_str(DispatchState* ds, const char* port, char* str);

#define DISPATCH(ds, port, val) _Generic((val), \
    int: dispatch_int, \
    float: dispatch_float, \
    char*: dispatch_str \
)(ds, port, val)

DispatchState* dispatch_module_state(void);
Module* dispatch_module(void);

#endif
