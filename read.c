#include "read.h"
#include "memory_safety.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static ReadState read_state = {0};

/* Nonempty text filling the field, zero-padded past the NUL. */
static int read_padded_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == 0 || i == size) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int read_history_index(const ReadState* r, const char* path) {
    for (int i = 0; i < r->history_count; i++) {
        if (strcmp(r->history[i], path) == 0) return i;
    }
    return -1;
}

static int read_history_valid(const ReadState* r) {
    return r->history_count >= 0 &&
           r->history_count <= MAX_READ_HISTORY;
}

void read_init(void* state) {
    ReadState* r = (ReadState*)state;
    /* Nothing read yet: no path, buffer, count, or history
     * is invented, and no stale history survives re-init. */
    if (r) memset(r, 0, sizeof(*r));
}

int read_file(ReadState* r, const char* path) {
    if (!r || !path || path[0] == '\0' ||
        strlen(path) >= MAX_FILE_PATH || !read_history_valid(r) ||
        r->read_count == LONG_MAX) {
        return -1;
    }
    /* A new path must fit the history before anything moves. */
    if (read_history_index(r, path) < 0 &&
        r->history_count >= MAX_READ_HISTORY) {
        return -1;
    }
    FILE* fp = fopen(path, "rb");
    if (!fp) return -1;
    char buffer[MAX_READ_BUFFER];
    long size = -1;
    if (fseek(fp, 0, SEEK_END) == 0) size = ftell(fp);
    if (size < 0 || size >= MAX_READ_BUFFER ||
        fseek(fp, 0, SEEK_SET) != 0 ||
        fread(buffer, 1, (size_t)size, fp) != (size_t)size) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    if (r->total_bytes_read > (size_t)-1 - (size_t)size) return -1;
    memcpy(r->buffer, buffer, (size_t)size);
    r->buffer[size] = '\0';
    r->bytes_read = (int)size;
    safe_strcpy(r->path, path, sizeof(r->path));
    r->last_read = time(NULL);
    r->read_count++;
    r->total_bytes_read += (size_t)size;
    read_add_to_history(r, path);
    return r->bytes_read;
}

const char* read_get_buffer(ReadState* r) {
    return r ? r->buffer : NULL;
}

int read_get_bytes(ReadState* r) {
    return r ? r->bytes_read : 0;
}

int read_has_file(ReadState* r) {
    if (!r || r->path[0] == '\0') return 0;
    FILE* fp = fopen(r->path, "rb");
    if (!fp) return 0;
    fclose(fp);
    return 1;
}

void read_add_to_history(ReadState* r, const char* path) {
    if (!r || !path || path[0] == '\0' ||
        strlen(path) >= MAX_FILE_PATH || !read_history_valid(r) ||
        r->history_count >= MAX_READ_HISTORY ||
        read_history_index(r, path) >= 0) {
        return;
    }
    safe_strcpy(r->history[r->history_count], path,
                sizeof(r->history[0]));
    r->history_count++;
}

int read_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(ReadReportMsg) ||
        !read_history_valid(&read_state)) {
        return -1;
    }
    ReadReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!read_padded_field(payload.path, sizeof(payload.path)) ||
        payload.bytes_read < 0 ||
        payload.bytes_read >= MAX_READ_BUFFER ||
        payload.read_count < 1 ||
        payload.total_bytes_read < payload.bytes_read ||
        payload.last_read < 0) {
        return -1;
    }
    if (read_history_index(&read_state, payload.path) < 0 &&
        read_state.history_count >= MAX_READ_HISTORY) {
        return -1;
    }
    safe_strcpy(read_state.path, payload.path, sizeof(read_state.path));
    /* Content was not reported; clear it rather than leave
     * a stale buffer claiming to belong to this path. */
    memset(read_state.buffer, 0, sizeof(read_state.buffer));
    read_state.bytes_read = (int)payload.bytes_read;
    read_state.read_count = (long)payload.read_count;
    read_state.total_bytes_read = (size_t)payload.total_bytes_read;
    read_state.last_read = (time_t)payload.last_read;
    read_add_to_history(&read_state, payload.path);
    return 0;
}

void read_run(void* state) {
    (void)state;
}

void read_cleanup(void* state) {
    ReadState* r = (ReadState*)state;
    if (r) memset(r, 0, sizeof(*r));
}

ReadState* read_module_state(void) {
    return &read_state;
}

Module* read_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "read", &read_state, read_init, read_run, read_cleanup);
    }
    return &m;
}
