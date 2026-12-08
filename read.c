#include "read.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#endif

static ReadState read_state = {0};

void read_init(void* state) {
    ReadState* r = (ReadState*)state;
    r->path[0] = '\0';
    r->buffer[0] = '\0';
    r->bytes_read = 0;
    r->read_count = 0;
    r->total_bytes_read = 0;
    r->last_read = 0;
    r->history_count = 0;
    printf("[Read] Module initialized\n");
}

int read_file(ReadState* r, const char* path) {
    if (!r || !path) return -1;

    FILE* fp = fopen(path, "rb");
    if (!fp) {
        return -1;
    }

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (size < 0) {
        fclose(fp);
        return -1;
    }

    if (size >= MAX_READ_BUFFER) {
        size = MAX_READ_BUFFER - 1;
    }

    size_t bytes = fread(r->buffer, 1, size, fp);
    fclose(fp);

    r->buffer[bytes] = '\0';
    r->bytes_read = (int)bytes;
    strncpy(r->path, path, MAX_FILE_PATH - 1);
    r->path[MAX_FILE_PATH - 1] = '\0';
    r->last_read = time(NULL);
    r->read_count++;
    r->total_bytes_read += bytes;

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
    if (!r) return 0;
    FILE* fp = fopen(r->path, "rb");
    if (fp) {
        fclose(fp);
        return 1;
    }
    return 0;
}

void read_add_to_history(ReadState* r, const char* path) {
    if (!r || !path) return;

    for (int i = 0; i < r->history_count; i++) {
        if (strcmp(r->history[i], path) == 0) {
            return;
        }
    }

    if (r->history_count < MAX_READ_HISTORY) {
        strncpy(r->history[r->history_count++], path, MAX_FILE_PATH - 1);
        r->history[r->history_count - 1][MAX_FILE_PATH - 1] = '\0';
    }
}

void read_run(void* state) {
    ReadState* r = (ReadState*)state;
    SystemContext* ctx = agi_context();
    if (!r || !ctx) return;

    if (r->read_count > 0) {
        emit_action(ctx, 1, 0.02f, 103);
    }
}

void read_cleanup(void* state) {
    ReadState* r = (ReadState*)state;
    if (r) {
        printf("[Read] Files read: %ld\n", r->read_count);
        printf("[Read] Total bytes: %zu\n", r->total_bytes_read);
        printf("[Read] Files in history: %d\n", r->history_count);
    }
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
