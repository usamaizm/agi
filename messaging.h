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

/* Handler tranche 8: typed MSG_REQUEST commands. DISPATCH sends
 * an empty payload to the handler already registered for dst;
 * BROADCAST sends to every registered handler and abstains (-1)
 * when the table is empty; QUERY_REGISTERED returns 0 only when
 * dst is registered. Registration itself never happens by
 * message (a function pointer cannot cross the wire). */
#define MESSAGING_CMD_MAGIC 0x4d534731u /* "MSG1" */
typedef enum {
    MESSAGING_CMD_DISPATCH = 1,
    MESSAGING_CMD_BROADCAST,
    MESSAGING_CMD_QUERY_REGISTERED
} MessagingCmdOp;
typedef struct {
    uint32_t magic;
    int32_t op;            /* MessagingCmdOp */
    char dst[32];          /* zero-padded; empty only for BROADCAST */
    int32_t type;          /* MessageType range, not MSG_NONE */
} MessagingCmdMsg;

MessagingState* messaging_module_state(void);
Module* messaging_module(void);

#endif
