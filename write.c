#include "write.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#endif

static WriteState write_state = {0};

void write_init(void* state) {
    WriteState* w = (WriteState*)state;
    w->path[0] = '\0';
    w->buffer[0] = '\0';
    w->bytes_written = 0;
    w->write_count = 0;
    w->total_bytes_written = 0;
    w->last_write = 0;
    w->history_count = 0;
    w->append_mode = 0;
    printf("[Write] Module initialized\n");
}

int write_file(WriteState* w, const char* path, const char* content) {
    if (!w || !path || !content) return -1;

    FILE* fp = fopen(path, "wb");
    if (!fp) {
        return -1;
    }

    size_t len = strlen(content);
    size_t written = fwrite(content, 1, len, fp);
    fclose(fp);

    w->bytes_written = (int)written;
    strncpy(w->path, path, MAX_FILE_PATH - 1);
    w->path[MAX_FILE_PATH - 1] = '\0';
    w->last_write = time(NULL);
    w->write_count++;
    w->total_bytes_written += written;

    write_add_to_history(w, path);

    return w->bytes_written;
}

int write_append(WriteState* w, const char* path, const char* content) {
    if (!w || !path || !content) return -1;

    FILE* fp = fopen(path, "ab");
    if (!fp) {
        return -1;
    }

    size_t len = strlen(content);
    size_t written = fwrite(content, 1, len, fp);
    fclose(fp);

    w->bytes_written = (int)written;
    strncpy(w->path, path, MAX_FILE_PATH - 1);
    w->path[MAX_FILE_PATH - 1] = '\0';
    w->last_write = time(NULL);
    w->write_count++;
    w->total_bytes_written += written;

    write_add_to_history(w, path);

    return w->bytes_written;
}

void write_set_buffer(WriteState* w, const char* data) {
    if (!w || !data) return;
    strncpy(w->buffer, data, MAX_WRITE_BUFFER - 1);
    w->buffer[MAX_WRITE_BUFFER - 1] = '\0';
}

const char* write_get_buffer(WriteState* w) {
    return w ? w->buffer : NULL;
}

int write_get_bytes(WriteState* w) {
    return w ? w->bytes_written : 0;
}

void write_add_to_history(WriteState* w, const char* path) {
    if (!w || !path) return;

    for (int i = 0; i < w->history_count; i++) {
        if (strcmp(w->history[i], path) == 0) {
            return;
        }
    }

    if (w->history_count < MAX_WRITE_HISTORY) {
        strncpy(w->history[w->history_count++], path, MAX_FILE_PATH - 1);
        w->history[w->history_count - 1][MAX_FILE_PATH - 1] = '\0';
    }
}

void write_run(void* state) {
    WriteState* w = (WriteState*)state;
    SystemContext* ctx = agi_context();
    if (!w || !ctx) return;

    if (w->write_count > 0) {
        emit_action(ctx, 1, 0.02f, 104);
    }
}

void write_cleanup(void* state) {
    WriteState* w = (WriteState*)state;
    if (w) {
        printf("[Write] Files written: %ld\n", w->write_count);
        printf("[Write] Total bytes: %ld\n", w->total_bytes_written);
        printf("[Write] Files in history: %d\n", w->history_count);
    }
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
