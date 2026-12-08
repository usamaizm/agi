#ifndef READ_H
#define READ_H

#include "module.h"
#include <stddef.h>
#include <stddef.h>
#include <time.h>

#define MAX_READ_BUFFER 1024
#define MAX_FILE_PATH 256
#define MAX_READ_HISTORY 32

typedef struct {
    char path[MAX_FILE_PATH];
    char buffer[MAX_READ_BUFFER];
    int bytes_read;
    long read_count;
    size_t total_bytes_read;
    time_t last_read;
    char history[MAX_READ_HISTORY][MAX_FILE_PATH];
    int history_count;
} ReadState;

void read_init(void* state);
void read_run(void* state);
void read_cleanup(void* state);

int read_file(ReadState* r, const char* path);
const char* read_get_buffer(ReadState* r);
int read_get_bytes(ReadState* r);
int read_has_file(ReadState* r);
void read_add_to_history(ReadState* r, const char* path);

ReadState* read_module_state(void);
Module* read_module(void);

#endif
