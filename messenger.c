#include "messenger.h"
#include "memory_safety.h"
#include <time.h>
#include <string.h>
#include <stdlib.h>

void messenger_init(void* state) {
    MessengerState* ms = (MessengerState*)state;
    ms->log_count = 0;
    ms->delivered_count = 0;
    ms->failed_count = 0;
    memset(ms->message_log, 0, sizeof(ms->message_log));
}

void messenger_run(void* state) {
    /* Delivery requires an explicit receiver acknowledgement. */
    (void)state;
}

void messenger_cleanup(void* state) {
    (void)state;
}

int messenger_send(MessengerState* ms, const char* src, const char* dst, int type, const void* data, int size) {
    (void)data;
    (void)size;
    if (!ms || !src || !dst) return -1;
    if (ms->log_count >= MAX_MESSAGE_LOG) {
        ms->failed_count++;
        return -1;
    }

    MessageEntry* e = &ms->message_log[ms->log_count];
    strncpy(e->src, src, MESSAGE_NAME_MAX - 1);
    e->src[MESSAGE_NAME_MAX - 1] = '\0';
    strncpy(e->dst, dst, MESSAGE_NAME_MAX - 1);
    e->dst[MESSAGE_NAME_MAX - 1] = '\0';
    e->type = type;
    e->timestamp = time(NULL);
    e->delivered = 0;
    ms->log_count++;
    return 0;
}

int messenger_receive(MessengerState* ms, const char* dst, int* out_type, void* out_data, int max_size, int* out_size) {
    if (!ms || !dst) return -1;

    for (int i = 0; i < ms->log_count; i++) {
        if (strcmp(ms->message_log[i].dst, dst) == 0 && !ms->message_log[i].delivered) {
            ms->message_log[i].delivered = 1;
            ms->delivered_count++;
            if (out_type) *out_type = ms->message_log[i].type;
            if (out_data && out_size && max_size > 0) {
                int copy_size = max_size < (int)sizeof(int) ? max_size : (int)sizeof(int);
                memcpy(out_data, &ms->message_log[i].type, (size_t)copy_size);
                *out_size = copy_size;
            }
            return 0;
        }
    }
    return -1;
}

int messenger_broadcast(MessengerState* ms, const char* src, int type, const void* data, int size) {
    if (!ms || !src) return -1;

    int sent = 0;
    for (int i = 0; i < ms->log_count; i++) {
        if (ms->message_log[i].delivered && strcmp(ms->message_log[i].src, src) != 0) {
            if (messenger_send(ms, src, ms->message_log[i].src, type, data, size) == 0) {
                sent++;
            }
        }
    }
    return sent;
}

void messenger_get_stats(MessengerState* ms, int* delivered, int* failed) {
    if (!ms) return;
    if (delivered) *delivered = ms->delivered_count;
    if (failed) *failed = ms->failed_count;
}

static MessengerState state = {0};

MessengerState* messenger_module_state(void) {
    return &state;
}

Module* messenger_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "messenger", &state, messenger_init, messenger_run, messenger_cleanup);
    }
    return &m;
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int messenger_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

int messenger_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MessengerLogMsg)) {
        return -1;
    }
    MessengerLogMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!messenger_padded_field(payload.src, sizeof(payload.src)) ||
        !messenger_padded_field(payload.dst, sizeof(payload.dst)) ||
        payload.type <= MSG_NONE || payload.type > MSG_OBSERVATION ||
        state.log_count >= MAX_MESSAGE_LOG) {
        return -1;
    }
    return messenger_send(&state, payload.src, payload.dst,
                          payload.type, NULL, 0);
}
