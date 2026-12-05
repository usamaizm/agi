#ifndef IO_H
#define IO_H

#include "module.h"

#define INPUT_BUFFER_SIZE 256
#define OUTPUT_BUFFER_SIZE 256

typedef struct {
    char input[INPUT_BUFFER_SIZE];
    char output[OUTPUT_BUFFER_SIZE];
    int input_ready;
} IOState;

void io_init(void* state);
void io_run(void* state);
void io_cleanup(void* state);

void io_write(IOState* io, const char* msg);
const char* io_read(IOState* io);

IOState* io_module_state(void);
Module* io_module(void);

#endif
