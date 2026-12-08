#ifndef STREAM_H
#define STREAM_H

#include "module.h"
#include <stdbool.h>
#include <stddef.h>
#include <time.h>

#define MAX_STREAMS 16
#define MAX_SUBSCRIBERS 8
#define STREAM_BUFFER_SIZE 64

typedef enum {
    STREAM_TYPE_TEXT = 1,
    STREAM_TYPE_DATA = 2,
    STREAM_TYPE_EVENT = 3,
    STREAM_TYPE_CONTROL = 4
} StreamType;

typedef enum {
    STREAM_STATUS_ACTIVE = 1,
    STREAM_STATUS_PAUSED = 2,
    STREAM_STATUS_CLOSED = 3
} StreamStatus;

typedef struct {
    unsigned char data[STREAM_BUFFER_SIZE];
    size_t size;
    time_t timestamp;
    int sender_port;
} StreamChunk;

typedef struct {
    char stream_name[32];
    StreamType type;
    StreamStatus state;
    StreamChunk buffer[STREAM_BUFFER_SIZE];
    int buffer_head;
    int buffer_tail;
    int chunk_count;
    int subscribers[MAX_SUBSCRIBERS];
    int subscriber_count;
    time_t created_at;
    time_t last_activity;
    size_t total_bytes;
} Stream;

typedef struct {
    Stream streams[MAX_STREAMS];
    int stream_count;
    long total_chunks_processed;
    size_t total_bytes_transferred;
} StreamState;

void stream_init(void* state);
void stream_run(void* state);
void stream_cleanup(void* state);

int stream_create(StreamState* sm, const char* name, StreamType type);
int stream_open(StreamState* sm, const char* name);
int stream_close(StreamState* sm, const char* name);
int stream_subscribe(StreamState* sm, const char* name, int port);
int stream_unsubscribe(StreamState* sm, const char* name, int port);
int stream_write(StreamState* sm, const char* name, const void* data, size_t size, int sender_port);
int stream_read(StreamState* sm, const char* name, void* data, size_t* size);
int stream_available(StreamState* sm, const char* name);
int stream_broadcast(StreamState* sm, const char* name, const void* data, size_t size);

StreamState* stream_module_state(void);
Module* stream_module(void);

#endif