#ifndef SEND_H
#define SEND_H

#include "module.h"

typedef struct {
    int sent_count;
    int last_sent_type;
    int bytes_sent;
    int error_count;
} SendState;

void send_init(void* state);
void send_run(void* state);
void send_cleanup(void* state);

int send_message(SendState* ss, const char* port, int type, void* data, int size);

int send_int_impl(SendState* ss, const char* port, int val);
int send_float_impl(SendState* ss, const char* port, float val);
int send_str_impl(SendState* ss, const char* port, char* str);

#define send_int(ss, port, val) send_int_impl(ss, port, val)
#define send_float(ss, port, val) send_float_impl(ss, port, val)
#define send_str(ss, port, str) send_str_impl(ss, port, str)

SendState* send_module_state(void);
Module* send_module(void);

#endif
