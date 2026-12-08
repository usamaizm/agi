#ifndef MESSAGE_H
#define MESSAGE_H

#include "module.h"

typedef struct {
    int id;
    char source_port[32];
    char dest_port[32];
    int type;
    int payload_size;
    long timestamp;
} AppMessage;

typedef struct {
    int msg_count;
    int last_id;
} MessageState;

void message_init(void* state);
void message_run(void* state);
void message_cleanup(void* state);

int message_create(const char* src, const char* dst, int type, int payload_size);
void message_destroy(AppMessage* msg);

MessageState* message_module_state(void);
Module* message_module(void);

#endif
