#include "messaging.h"
#include "context.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

static MessagingState state = {0};

void messaging_init(void* s) {
    MessagingState* ms = (MessagingState*)s;
    memset(ms->handler_table, 0, sizeof(ms->handler_table));
    ms->table_count = 0;
    ms->dispatch_count = 0;
    ms->last_dispatch_time = 0;
}

void messaging_run(void* s) {
    MessagingState* ms = (MessagingState*)s;
    SystemContext* ctx = agi_context();
    if (!ms || !ctx) return;

    if (ms->table_count > 0 && (rand() % 100) < 10) {
        ms->dispatch_count++;
        ms->last_dispatch_time = time(NULL);
        emit_action(ctx, 1, 0.12f, 49);
    }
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
