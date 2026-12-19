#ifndef MESSAGING_H
#define MESSAGING_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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

/* Binary MSG_NOTIFY payload for messaging_handle_message. */
typedef struct {
    char dst[32];  /* nonempty, zero-padded, registered port */
    int32_t type;  /* MessageType range, not MSG_NONE */
} MessagingDispatchMsg;

/* Real handler (dummy-handler tranche 7): MSG_NOTIFY
 * MessagingDispatchMsg dispatches an empty payload to the
 * handler already registered for dst. Unregistered ports and
 * malformed payloads reject (-1) with state untouched; the
 * handler registers nothing itself. */
int messaging_handle_message(const Message* msg);

MessagingState* messaging_module_state(void);
Module* messaging_module(void);

#endif
