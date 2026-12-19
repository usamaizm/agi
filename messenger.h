#ifndef MESSENGER_H
#define MESSENGER_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_MESSAGE_LOG 64
#define MESSAGE_NAME_MAX 32

typedef struct {
    char src[MESSAGE_NAME_MAX];
    char dst[MESSAGE_NAME_MAX];
    int type;
    time_t timestamp;
    int delivered;
} MessageEntry;

typedef struct {
    MessageEntry message_log[MAX_MESSAGE_LOG];
    int log_count;
    int delivered_count;
    int failed_count;
} MessengerState;

void messenger_init(void* state);
void messenger_run(void* state);
void messenger_cleanup(void* state);

int messenger_send(MessengerState* ms, const char* src, const char* dst, int type, const void* data, int size);
int messenger_receive(MessengerState* ms, const char* dst, int* out_type, void* out_data, int max_size, int* out_size);
int messenger_broadcast(MessengerState* ms, const char* src, int type, const void* data, int size);
void messenger_get_stats(MessengerState* ms, int* delivered, int* failed);

/* Binary MSG_NOTIFY payload for messenger_handle_message. */
typedef struct {
    char src[MESSAGE_NAME_MAX]; /* nonempty, zero-padded */
    char dst[MESSAGE_NAME_MAX]; /* nonempty, zero-padded */
    int32_t type;               /* MessageType range, not MSG_NONE */
} MessengerLogMsg;

/* Real handler (dummy-handler tranche 7): MSG_NOTIFY
 * MessengerLogMsg logs a producer-reported message as
 * undelivered; no delivery is claimed or attempted. A full log
 * and malformed payloads reject (-1) with state untouched. */
int messenger_handle_message(const Message* msg);

MessengerState* messenger_module_state(void);
Module* messenger_module(void);

#endif
