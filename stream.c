#include "stream.h"
#include "context.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static StreamState stream_state = {0};
static Module stream_mod;

void stream_init(void* state) {
    StreamState* s = (StreamState*)state;
    s->stream_count = 0;
    s->total_chunks_processed = 0;
    s->total_bytes_transferred = 0;
    printf("[Stream] Module initialized\n");
}

void stream_run(void* state) {
    StreamState* s = (StreamState*)state;
    SystemContext* ctx = agi_context();
    if (!s || !ctx) return;

    for (int i = 0; i < s->stream_count; i++) {
        Stream* st = &s->streams[i];
        if (st->state == STREAM_STATUS_ACTIVE && st->chunk_count > 0) {
            unsigned char tmp[STREAM_BUFFER_SIZE];
            size_t sz = STREAM_BUFFER_SIZE;
            if (stream_read(s, st->stream_name, tmp, &sz) == 0) {
                s->total_chunks_processed++;
            }
        }
    }

    if (s->stream_count > 0) {
        emit_action(ctx, 1, 0.1f, 32);
    }
}

void stream_cleanup(void* state) {
    StreamState* s = (StreamState*)state;
    if (s) {
        printf("[Stream] Streams: %d, chunks: %ld, bytes: %ld\n",
               s->stream_count, s->total_chunks_processed, s->total_bytes_transferred);
    }
}

int stream_create(StreamState* sm, const char* name, StreamType type) {
    if (!sm || !name || sm->stream_count >= MAX_STREAMS) return -1;

    Stream* s = &sm->streams[sm->stream_count++];
    strncpy(s->stream_name, name, 31);
    s->stream_name[31] = '\0';
    s->type = type;
    s->state = STREAM_STATUS_ACTIVE;
    s->buffer_head = 0;
    s->buffer_tail = 0;
    s->chunk_count = 0;
    s->subscriber_count = 0;
    s->created_at = time(NULL);
    s->last_activity = time(NULL);
    s->total_bytes = 0;

    return sm->stream_count - 1;
}

int stream_find(StreamState* sm, const char* name) {
    if (!sm || !name) return -1;
    for (int i = 0; i < sm->stream_count; i++) {
        if (strcmp(sm->streams[i].stream_name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int stream_open(StreamState* sm, const char* name) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;
    sm->streams[idx].state = STREAM_STATUS_ACTIVE;
    return 0;
}

int stream_close(StreamState* sm, const char* name) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;
    sm->streams[idx].state = STREAM_STATUS_CLOSED;
    return 0;
}

int stream_subscribe(StreamState* sm, const char* name, int port) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;

    Stream* s = &sm->streams[idx];
    if (s->subscriber_count >= MAX_SUBSCRIBERS) return -1;

    s->subscribers[s->subscriber_count++] = port;
    return 0;
}

int stream_unsubscribe(StreamState* sm, const char* name, int port) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;

    Stream* s = &sm->streams[idx];
    for (int i = 0; i < s->subscriber_count; i++) {
        if (s->subscribers[i] == port) {
            for (int j = i; j < s->subscriber_count - 1; j++) {
                s->subscribers[j] = s->subscribers[j + 1];
            }
            s->subscriber_count--;
            return 0;
        }
    }
    return -1;
}

int stream_write(StreamState* sm, const char* name, const void* data, size_t size, int sender_port) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;

    Stream* s = &sm->streams[idx];
    if (s->state != STREAM_STATUS_ACTIVE) return -1;
    if (size > STREAM_BUFFER_SIZE) size = STREAM_BUFFER_SIZE;

    StreamChunk* chunk = &s->buffer[s->buffer_tail];
    if (data && size > 0) {
        memcpy(chunk->data, data, size);
    }
    chunk->size = size;
    chunk->timestamp = time(NULL);
    chunk->sender_port = sender_port;

    s->buffer_tail = (s->buffer_tail + 1) % STREAM_BUFFER_SIZE;
    if (s->chunk_count < STREAM_BUFFER_SIZE) {
        s->chunk_count++;
    } else {
        s->buffer_head = (s->buffer_head + 1) % STREAM_BUFFER_SIZE;
    }

    s->last_activity = time(NULL);
    s->total_bytes += size;
    sm->total_chunks_processed++;
    sm->total_bytes_transferred += size;

    return 0;
}

int stream_read(StreamState* sm, const char* name, void* data, size_t* size) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;

    Stream* s = &sm->streams[idx];
    if (s->chunk_count == 0) return -1;

    StreamChunk* chunk = &s->buffer[s->buffer_head];
    if (data && size && *size >= chunk->size) {
        memcpy(data, chunk->data, chunk->size);
        *size = chunk->size;
    }

    s->buffer_head = (s->buffer_head + 1) % STREAM_BUFFER_SIZE;
    s->chunk_count--;

    return 0;
}

int stream_available(StreamState* sm, const char* name) {
    int idx = stream_find(sm, name);
    if (idx < 0) return 0;
    return sm->streams[idx].chunk_count;
}

int stream_broadcast(StreamState* sm, const char* name, const void* data, size_t size) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;

    Stream* s = &sm->streams[idx];
    int sent = 0;

    for (int i = 0; i < s->subscriber_count; i++) {
        if (stream_write(sm, name, data, size, s->subscribers[i]) == 0) {
            sent++;
        }
    }

    return sent;
}

StreamState* stream_module_state(void) {
    return &stream_state;
}

Module* stream_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "stream", &stream_state, stream_init, stream_run, stream_cleanup);
    }
    return &m;
}