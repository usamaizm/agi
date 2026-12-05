#ifndef RECEIVE_H
#define RECEIVE_H

#include "module.h"

#define RECEIVE_QUEUE_MAX 64
#define RECEIVE_PORT_MAX 32

typedef struct {
    int type;
    char port[RECEIVE_PORT_MAX];
    char data[256];
    int size;
} ReceiveEntry;

typedef struct {
    ReceiveEntry queue[RECEIVE_QUEUE_MAX];
    int queue_head;
    int queue_tail;
    int queue_size;
    int recv_count;
    int last_recv_type;
    int bytes_received;
} ReceiveState;

void receive_init(void* state);
void receive_run(void* state);
void receive_cleanup(void* state);

int receive_poll(ReceiveState* rs, const char* port, int* out_type, void* out_data, int max_size);
int receive_peek(ReceiveState* rs, const char* port);
int receive_push(ReceiveState* rs, const char* port, int type, const void* data, int size);

int receive_int(ReceiveState* rs, const char* port, int* out_val);
int receive_float(ReceiveState* rs, const char* port, float* out_val);
int receive_str(ReceiveState* rs, const char* port, char* out_str, int max_size);

ReceiveState* receive_module_state(void);
Module* receive_module(void);

#endif
