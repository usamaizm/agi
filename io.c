#include "io.h"
#include "protocols.h"
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#endif

static IOState io_state = {0};

static int stdin_ready(void) {
#ifdef _WIN32
    return _kbhit();
#else
    struct timeval tv = {0, 0};
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(STDIN_FILENO, &rfds);
    return select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv) > 0;
#endif
}

void io_init(void* state) {
    IOState* io = (IOState*)state;
    if (!io) return;
    memset(io, 0, sizeof(*io));
}

void io_run(void* state) {
    IOState* io = (IOState*)state;
    if (!io) return;

    /* Single pending-input slot: never overwrite a line the message
     * handler (or a previous read) stored and nobody consumed yet.
     * Dispatch wakes io_run right after io_handle_message, and with
     * piped stdin the next line is already readable — reading it
     * here would eat a command and replace the routed line. */
    if (!io->input_ready && stdin_ready() &&
        fgets(io->input, INPUT_BUFFER_SIZE, stdin) != NULL) {
        io->input[strcspn(io->input, "\n")] = '\0';
        io->input_ready = io->input[0] != '\0';
    }

    if (io->output[0] != '\0') {
        fputs(io->output, stdout);
        fflush(stdout);
        io->output[0] = '\0';
    }
}

void io_cleanup(void* state) {
    (void)state;
}

void io_write(IOState* io, const char* msg) {
    if (!io || !msg) return;
    strncpy(io->output, msg, OUTPUT_BUFFER_SIZE - 1);
    io->output[OUTPUT_BUFFER_SIZE - 1] = '\0';
}

const char* io_read(IOState* io) {
    if (!io || !io->input_ready) return NULL;
    io->input_ready = 0;
    return io->input;
}

IOState* io_module_state(void) {
    return &io_state;
}

Module* io_module(void) {
    static Module m = {0};
    if (!m.name[0])
        module_create(&m, "io", &io_state, io_init, io_run, io_cleanup);
    return &m;
}

static int io_text_payload(const Message* msg, size_t max) {
    return msg && msg->size >= 2 && msg->size <= max &&
           msg->data[msg->size - 1] == '\0' &&
           memchr(msg->data, '\0', msg->size) == msg->data + msg->size - 1;
}

int io_handle_message(const Message* msg) {
    if (!msg) return -1;
    if (msg->type == MSG_NOTIFY &&
        io_text_payload(msg, INPUT_BUFFER_SIZE)) {
        memcpy(io_state.input, msg->data, msg->size);
        io_state.input_ready = 1;
        return 0;
    }
    if (msg->type == MSG_REQUEST &&
        io_text_payload(msg, OUTPUT_BUFFER_SIZE)) {
        io_write(&io_state, msg->data);
        if (msg->from_port >= 0) {
            IoCommandReplyMsg reply;
            memset(&reply, 0, sizeof(reply));
            reply.result = 0;
            reply.queued_bytes = (int)strlen(io_state.output);
            int self = port_find(get_port_manager(), "io");
            proto_respond(self, msg, &reply, sizeof(reply));
        }
        return 0;
    }
    return -1;
}
