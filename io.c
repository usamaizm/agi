#include "io.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#else
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
#endif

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
    io->input[0] = '\0';
    io->output[0] = '\0';
    io->input_ready = 0;
}

void io_run(void* state) {
    IOState* io = (IOState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    if (stdin_ready()) {
        if (fgets(io->input, INPUT_BUFFER_SIZE, stdin) != NULL) {
            io->input[strcspn(io->input, "\n")] = 0;
            if (strlen(io->input) > 0) {
                io->input_ready = 1;
            }
        }
    }

    if (io->output[0] != '\0') {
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
    if (!m.name[0]) {
        module_create(&m, "io", &io_state, io_init, io_run, io_cleanup);
    }
    return &m;
}
