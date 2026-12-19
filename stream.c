#include "stream.h"

#include <limits.h>
#include <string.h>
#include <time.h>

static StreamState stream_state = {0};

static int stream_padded(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int stream_find(StreamState* sm, const char* name) {
    if (!sm || !name || !name[0] || strlen(name) >= 32 ||
        sm->stream_count < 0 || sm->stream_count > MAX_STREAMS) {
        return -1;
    }
    for (int i = 0; i < sm->stream_count; i++) {
        if (strcmp(sm->streams[i].stream_name, name) == 0) {
            return i;
        }
    }
    return -1;
}

void stream_init(void* state) {
    StreamState* s = (StreamState*)state;
    if (!s) return;
    memset(s, 0, sizeof(StreamState));
}

void stream_run(void* state) {
    /* Ticking consumes no chunks. */
    (void)state;
}

void stream_cleanup(void* state) {
    stream_init(state);
}

int stream_create(StreamState* sm, const char* name, StreamType type) {
    if (!sm || !name || !name[0] || strlen(name) >= 32 ||
        type < STREAM_TYPE_TEXT || type > STREAM_TYPE_CONTROL ||
        sm->stream_count < 0 || sm->stream_count >= MAX_STREAMS ||
        stream_find(sm, name) >= 0) {
        return -1; /* never truncates into a collision */
    }
    Stream* s = &sm->streams[sm->stream_count];
    memset(s, 0, sizeof(*s));
    memcpy(s->stream_name, name, strlen(name) + 1);
    s->type = type;
    s->state = STREAM_STATUS_ACTIVE;
    s->created_at = time(NULL);
    s->last_activity = s->created_at;
    return sm->stream_count++;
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
    if (idx < 0 || port < 0) return -1;
    Stream* s = &sm->streams[idx];
    if (s->subscriber_count < 0 ||
        s->subscriber_count >= MAX_SUBSCRIBERS) {
        return -1;
    }
    for (int i = 0; i < s->subscriber_count; i++) {
        if (s->subscribers[i] == port) return -1; /* duplicate */
    }
    s->subscribers[s->subscriber_count++] = port;
    return 0;
}

int stream_unsubscribe(StreamState* sm, const char* name, int port) {
    int idx = stream_find(sm, name);
    if (idx < 0 || port < 0) return -1;
    Stream* s = &sm->streams[idx];
    if (s->subscriber_count < 0 ||
        s->subscriber_count > MAX_SUBSCRIBERS) {
        return -1;
    }
    for (int i = 0; i < s->subscriber_count; i++) {
        if (s->subscribers[i] == port) {
            for (int j = i; j < s->subscriber_count - 1; j++) {
                s->subscribers[j] = s->subscribers[j + 1];
            }
            s->subscriber_count--;
            s->subscribers[s->subscriber_count] = 0;
            return 0;
        }
    }
    return -1;
}

int stream_write(StreamState* sm, const char* name, const void* data, size_t size, int sender_port) {
    int idx = stream_find(sm, name);
    if (idx < 0 || sender_port < 0 ||
        size > STREAM_BUFFER_SIZE || (size > 0 && !data)) {
        return -1; /* never truncates a chunk */
    }
    Stream* s = &sm->streams[idx];
    if (s->state != STREAM_STATUS_ACTIVE ||
        s->chunk_count < 0 || s->chunk_count > STREAM_BUFFER_SIZE ||
        s->buffer_head < 0 || s->buffer_head >= STREAM_BUFFER_SIZE ||
        s->buffer_tail < 0 || s->buffer_tail >= STREAM_BUFFER_SIZE ||
        s->total_bytes > (size_t)-1 - size ||
        sm->total_bytes_transferred > (size_t)-1 - size ||
        sm->total_chunks_processed < 0 ||
        sm->total_chunks_processed >= LONG_MAX) {
        return -1;
    }
    StreamChunk* chunk = &s->buffer[s->buffer_tail];
    memset(chunk, 0, sizeof(*chunk));
    if (size > 0) memcpy(chunk->data, data, size);
    chunk->size = size;
    chunk->timestamp = time(NULL);
    chunk->sender_port = sender_port;
    s->buffer_tail = (s->buffer_tail + 1) % STREAM_BUFFER_SIZE;
    if (s->chunk_count < STREAM_BUFFER_SIZE) {
        s->chunk_count++;
    } else {
        s->buffer_head = (s->buffer_head + 1) % STREAM_BUFFER_SIZE;
    }
    s->last_activity = chunk->timestamp;
    s->total_bytes += size;
    sm->total_chunks_processed++;
    sm->total_bytes_transferred += size;
    return 0;
}

int stream_read(StreamState* sm, const char* name, void* data, size_t* size) {
    int idx = stream_find(sm, name);
    if (idx < 0 || !data || !size) return -1;
    Stream* s = &sm->streams[idx];
    if (s->chunk_count <= 0 || s->chunk_count > STREAM_BUFFER_SIZE ||
        s->buffer_head < 0 || s->buffer_head >= STREAM_BUFFER_SIZE) {
        return -1;
    }
    StreamChunk* chunk = &s->buffer[s->buffer_head];
    if (chunk->size > STREAM_BUFFER_SIZE || *size < chunk->size) {
        return -1; /* chunk stays queued, nothing truncated */
    }
    if (chunk->size > 0) memcpy(data, chunk->data, chunk->size);
    *size = chunk->size;
    memset(chunk, 0, sizeof(*chunk));
    s->buffer_head = (s->buffer_head + 1) % STREAM_BUFFER_SIZE;
    s->chunk_count--;
    return 0;
}

int stream_available(StreamState* sm, const char* name) {
    int idx = stream_find(sm, name);
    if (idx < 0) return -1;
    return sm->streams[idx].chunk_count;
}

int stream_broadcast(StreamState* sm, const char* name, const void* data, size_t size) {
    (void)data;
    (void)size;
    if (stream_find(sm, name) < 0) return -1;
    /* No delivery to subscriber ports exists: refuse rather
     * than counting local writes as sent. */
    return -1;
}

int stream_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(StreamReportMsg)) {
        return -1;
    }
    StreamReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!stream_padded(payload.name, sizeof(payload.name)) ||
        payload.type < STREAM_TYPE_TEXT ||
        payload.type > STREAM_TYPE_CONTROL ||
        payload.status < STREAM_STATUS_ACTIVE ||
        payload.status > STREAM_STATUS_CLOSED ||
        payload.total_bytes < 0 || payload.created_at < 0 ||
        payload.last_activity < payload.created_at ||
        stream_state.stream_count < 0 ||
        stream_state.stream_count >= MAX_STREAMS ||
        stream_find(&stream_state, payload.name) >= 0 ||
        (uint64_t)payload.total_bytes >
            (uint64_t)((size_t)-1) -
                (uint64_t)stream_state.total_bytes_transferred) {
        return -1;
    }
    Stream* s = &stream_state.streams[stream_state.stream_count];
    memset(s, 0, sizeof(*s));
    memcpy(s->stream_name, payload.name, sizeof(s->stream_name));
    s->type = (StreamType)payload.type;
    s->state = (StreamStatus)payload.status;
    s->created_at = (time_t)payload.created_at;
    s->last_activity = (time_t)payload.last_activity;
    s->total_bytes = (size_t)payload.total_bytes;
    stream_state.stream_count++;
    stream_state.total_bytes_transferred += (size_t)payload.total_bytes;
    return 0;
}

StreamState* stream_module_state(void) {
    return &stream_state;
}

Module* stream_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "stream", &stream_state, stream_init, stream_run,
                      stream_cleanup);
    }
    return &m;
}
