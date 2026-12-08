#ifndef MESSAGES_H
#define MESSAGES_H

#include "module.h"
#include "message.h"

#define MESSAGES_QUEUE_MAX 64

typedef struct {
    AppMessage queue[MESSAGES_QUEUE_MAX];
    int queue_head;
    int queue_tail;
    int queue_count;
    int dropped_count;
} MessagesState;

void messages_init(void* state);
void messages_run(void* state);
void messages_cleanup(void* state);

int messages_enqueue(MessagesState* ms, const AppMessage* msg);
int messages_dequeue(MessagesState* ms, AppMessage* out);
const AppMessage* messages_peek(MessagesState* ms);
void messages_flush(MessagesState* ms);

MessagesState* messages_module_state(void);
Module* messages_module(void);

#endif
