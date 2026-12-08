#ifndef WRITE_H
#define WRITE_H

#include "module.h"
#include <stddef.h>
#include <time.h>

#define MAX_WRITE_BUFFER 1024
#define MAX_FILE_PATH 256
#define MAX_WRITE_HISTORY 32

typedef struct {
    char path[MAX_FILE_PATH];
    char buffer[MAX_WRITE_BUFFER];
    int bytes_written;
    long write_count;
    size_t total_bytes_written;
    time_t last_write;
    char history[MAX_WRITE_HISTORY][MAX_FILE_PATH];
    int history_count;
    int append_mode;
} WriteState;

void write_init(void* state);
void write_run(void* state);
void write_cleanup(void* state);

int write_file(WriteState* w, const char* path, const char* content);
int write_append(WriteState* w, const char* path, const char* content);
void write_set_buffer(WriteState* w, const char* data);
const char* write_get_buffer(WriteState* w);
int write_get_bytes(WriteState* w);
void write_add_to_history(WriteState* w, const char* path);

WriteState* write_module_state(void);
Module* write_module(void);

#endif
