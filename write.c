#include "write.h"
#include "memory_safety.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static WriteState write_state = {0};

/* Nonempty text filling the field, zero-padded past the NUL. */
static int write_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int write_history_index(const WriteState* w, const char* path) {
    for (int i = 0; i < w->history_count; i++) {
        if (strcmp(w->history[i], path) == 0) return i;
    }
    return -1;
}

static int write_history_valid(const WriteState* w) {
    return w->history_count >= 0 &&
           w->history_count <= MAX_WRITE_HISTORY;
}

void write_init(void* state) {
    WriteState* w = (WriteState*)state;
    /* Nothing written yet: no path, buffer, count, history,
     * or append mode is invented, and no stale history
     * survives re-init. */
    if (w) memset(w, 0, sizeof(*w));
}

static int write_exact(WriteState* w, const char* path,
                       const char* content, int append_mode) {
    if (!w || !path || path[0] == '\0' || !content ||
        strlen(path) >= MAX_FILE_PATH || !write_history_valid(w) ||
        w->write_count == LONG_MAX ||
        strlen(content) > (size_t)INT_MAX) {
        return -1;
    }
    /* A new path must fit the history before anything moves. */
    if (write_history_index(w, path) < 0 &&
        w->history_count >= MAX_WRITE_HISTORY) {
        return -1;
    }
    size_t len = strlen(content);
    if (w->total_bytes_written > (size_t)-1 - len) return -1;
    FILE* fp = fopen(path, append_mode ? "ab" : "wb");
    if (!fp) return -1;
    size_t written = fwrite(content, 1, len, fp);
    int close_failed = fclose(fp) != 0;
    if (written != len || close_failed) return -1;
    w->bytes_written = (int)written;
    safe_strcpy(w->path, path, sizeof(w->path));
    w->last_write = time(NULL);
    w->write_count++;
    w->total_bytes_written += written;
    w->append_mode = append_mode;
    write_add_to_history(w, path);
    return w->bytes_written;
}

int write_file(WriteState* w, const char* path, const char* content) {
    return write_exact(w, path, content, 0);
}

int write_append(WriteState* w, const char* path, const char* content) {
    return write_exact(w, path, content, 1);
}

void write_set_buffer(WriteState* w, const char* data) {
    if (!w || !data || strlen(data) >= MAX_WRITE_BUFFER) return;
    safe_strcpy(w->buffer, data, sizeof(w->buffer));
}

const char* write_get_buffer(WriteState* w) {
    return w ? w->buffer : NULL;
}

int write_get_bytes(WriteState* w) {
    return w ? w->bytes_written : 0;
}

void write_add_to_history(WriteState* w, const char* path) {
    if (!w || !path || path[0] == '\0' ||
        strlen(path) >= MAX_FILE_PATH || !write_history_valid(w) ||
        w->history_count >= MAX_WRITE_HISTORY ||
        write_history_index(w, path) >= 0) {
        return;
    }
    safe_strcpy(w->history[w->history_count], path,
                sizeof(w->history[0]));
    w->history_count++;
}

int write_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(WriteReportMsg) ||
        !write_history_valid(&write_state)) {
        return -1;
    }
    WriteReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!write_padded_field(payload.path, sizeof(payload.path)) ||
        payload.bytes_written < 0 || payload.write_count < 1 ||
        payload.total_bytes_written < payload.bytes_written ||
        payload.last_write < 0 ||
        (payload.append_mode != 0 && payload.append_mode != 1)) {
        return -1;
    }
    if (write_history_index(&write_state, payload.path) < 0 &&
        write_state.history_count >= MAX_WRITE_HISTORY) {
        return -1;
    }
    safe_strcpy(write_state.path, payload.path, sizeof(write_state.path));
    /* Content was not reported; clear it rather than leave
     * a stale buffer claiming to belong to this path. */
    memset(write_state.buffer, 0, sizeof(write_state.buffer));
    write_state.bytes_written = (int)payload.bytes_written;
    write_state.write_count = (long)payload.write_count;
    write_state.total_bytes_written =
        (size_t)payload.total_bytes_written;
    write_state.last_write = (time_t)payload.last_write;
    write_state.append_mode = (int)payload.append_mode;
    write_add_to_history(&write_state, payload.path);
    return 0;
}

void write_run(void* state) {
    (void)state;
}

void write_cleanup(void* state) {
    WriteState* w = (WriteState*)state;
    if (w) memset(w, 0, sizeof(*w));
}

WriteState* write_module_state(void) {
    return &write_state;
}

Module* write_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "write", &write_state, write_init, write_run, write_cleanup);
    }
    return &m;
}
