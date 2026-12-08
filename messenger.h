#ifndef MESSENGER_H
#define MESSENGER_H

#include "module.h"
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

MessengerState* messenger_module_state(void);
Module* messenger_module(void);

#endif
