#ifndef IO_H
#define IO_H

#include "module.h"
#include "port.h"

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

/* Real handler (dummy-handler tranche 1): MSG_NOTIFY with
 * NUL-terminated text is sensory ingress — stored as pending input
 * (input_ready=1) for io_read. MSG_REQUEST with NUL-terminated
 * text queues output via io_write for io_run to flush and is
 * acknowledged with an IoCommandReplyMsg MSG_RESPONSE echoing
 * the request's correlation id. MSG_NOTIFY gets no reply. Any
 * other type/payload is rejected with state untouched. */
typedef struct { int result; int queued_bytes; } IoCommandReplyMsg;
int io_handle_message(const Message* msg);

IOState* io_module_state(void);
Module* io_module(void);

#endif
