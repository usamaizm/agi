#ifndef MESSAGING_H
#define MESSAGING_H

#include "module.h"
#include <time.h>

#define MESSAGING_HANDLER_MAX 32

typedef int (*MessageHandler)(const char* src, const char* dst, int type, void* data, int size);

typedef struct {
    char port[32];
    MessageHandler handler;
} HandlerEntry;

typedef struct {
    HandlerEntry handler_table[MESSAGING_HANDLER_MAX];
    int table_count;
    int dispatch_count;
    time_t last_dispatch_time;
} MessagingState;

void messaging_init(void* state);
void messaging_run(void* state);
void messaging_cleanup(void* state);

int messaging_register(MessagingState* ms, const char* port, MessageHandler handler);
int messaging_dispatch(MessagingState* ms, const char* src, const char* dst, int type, void* data, int size);
int messaging_broadcast(MessagingState* ms, const char* src, int type, void* data, int size);

MessagingState* messaging_module_state(void);
Module* messaging_module(void);

#endif
