#include "messaging.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>

static MessagingState state = {0};

void messaging_init(void* s) {
    MessagingState* ms = (MessagingState*)s;
    memset(ms->handler_table, 0, sizeof(ms->handler_table));
    ms->table_count = 0;
    ms->dispatch_count = 0;
    ms->last_dispatch_time = 0;
}

void messaging_run(void* s) {
    (void)s;
}

void messaging_cleanup(void* s) {
    MessagingState* ms = (MessagingState*)s;
    memset(ms->handler_table, 0, sizeof(ms->handler_table));
    ms->table_count = 0;
    ms->dispatch_count = 0;
}

int messaging_register(MessagingState* ms, const char* port, MessageHandler handler) {
    if (!ms || !port || !handler) return -1;
    if (ms->table_count >= MESSAGING_HANDLER_MAX) return 0;
    strncpy(ms->handler_table[ms->table_count].port, port, sizeof(ms->handler_table[ms->table_count].port) - 1);
    ms->handler_table[ms->table_count].port[sizeof(ms->handler_table[ms->table_count].port) - 1] = '\0';
    ms->handler_table[ms->table_count].handler = handler;
    ms->table_count++;
    return 1;
}

int messaging_dispatch(MessagingState* ms, const char* src, const char* dst, int type, void* data, int size) {
    if (!ms || !dst) return 0;
    for (int i = 0; i < ms->table_count; i++) {
        if (strcmp(ms->handler_table[i].port, dst) == 0) {
            ms->dispatch_count++;
            ms->last_dispatch_time = time(NULL);
            return ms->handler_table[i].handler(src, dst, type, data, size);
        }
    }
    return 0;
}

int messaging_broadcast(MessagingState* ms, const char* src, int type, void* data, int size) {
    if (!ms) return 0;
    int count = 0;
    for (int i = 0; i < ms->table_count; i++) {
        ms->dispatch_count++;
        ms->last_dispatch_time = time(NULL);
        ms->handler_table[i].handler(src, ms->handler_table[i].port, type, data, size);
        count++;
    }
    return count;
}

MessagingState* messaging_module_state(void) {
    return &state;
}

Module* messaging_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "messaging", &state, messaging_init, messaging_run, messaging_cleanup);
    }
    return &m;
}

/* Zero-padded fixed field: nonempty, NUL-terminated, all padding
 * after the terminator is zero. */
static int messaging_padded_field(const char* field, size_t size) {
    size_t len = 0;
    while (len < size && field[len] != '\0') len++;
    if (len == 0 || len == size) return 0;
    for (size_t i = len + 1; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int messaging_registered(const char* dst) {
    if (state.table_count < 0 || state.table_count > MESSAGING_HANDLER_MAX)
        return 0;
    for (int i = 0; i < state.table_count; i++) {
        if (strcmp(state.handler_table[i].port, dst) == 0) return 1;
    }
    return 0;
}

static int messaging_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(MessagingCmdMsg)) return -1;
    MessagingCmdMsg p;
    memcpy(&p, msg->data, sizeof(p));
    if (p.magic != MESSAGING_CMD_MAGIC ||
        p.type <= MSG_NONE || p.type > MSG_OBSERVATION) {
        return -1;
    }
    switch (p.op) {
    case MESSAGING_CMD_DISPATCH:
        if (!messaging_padded_field(p.dst, sizeof(p.dst)) ||
            !messaging_registered(p.dst)) return -1;
        return messaging_dispatch(&state, "messaging", p.dst,
                                  p.type, NULL, 0) == 0 ? 0 : -1;
    case MESSAGING_CMD_BROADCAST: {
        /* dst must be all-zero for broadcast */
        for (size_t i = 0; i < sizeof(p.dst); i++)
            if (p.dst[i] != '\0') return -1;
        }
        if (state.table_count <= 0) return -1; /* nobody to hear it */
        return messaging_broadcast(&state, "messaging", p.type,
                                   NULL, 0) > 0 ? 0 : -1;
    case MESSAGING_CMD_QUERY_REGISTERED:
        if (!messaging_padded_field(p.dst, sizeof(p.dst))) return -1;
        return messaging_registered(p.dst) ? 0 : -1;
    default:
        return -1;
    }
}

int messaging_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return messaging_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(MessagingDispatchMsg)) {
        return -1;
    }
    MessagingDispatchMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!messaging_padded_field(payload.dst, sizeof(payload.dst)) ||
        payload.type <= MSG_NONE || payload.type > MSG_OBSERVATION) {
        return -1;
    }
    int registered = 0;
    for (int i = 0; i < state.table_count; i++) {
        if (strcmp(state.handler_table[i].port, payload.dst) == 0) {
            registered = 1;
            break;
        }
    }
    if (!registered) return -1;
    return messaging_dispatch(&state, "messaging", payload.dst,
                              payload.type, NULL, 0) == 0 ? 0 : -1;
}
