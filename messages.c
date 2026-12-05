#include "messages.h"
#include "context.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

static MessagesState state = {0};

void messages_init(void* s) {
    MessagesState* ms = (MessagesState*)s;
    ms->queue_head = 0;
    ms->queue_tail = 0;
    ms->queue_count = 0;
    ms->dropped_count = 0;
}

void messages_run(void* s) {
    MessagesState* ms = (MessagesState*)s;
    SystemContext* ctx = agi_context();
    if (!ms || !ctx) return;

    if (ms->queue_count > 0 && (rand() % 100) < 20) {
        AppMessage out;
        if (messages_dequeue(ms, &out)) {
            emit_action(ctx, 1, 0.08f, 48);
        }
    }

    if (ms->dropped_count > 5) {
        emit_action(ctx, 2, 0.2f, 48);
    }
}

void messages_cleanup(void* s) {
    MessagesState* ms = (MessagesState*)s;
    memset(ms->queue, 0, sizeof(ms->queue));
    ms->queue_head = 0;
    ms->queue_tail = 0;
    ms->queue_count = 0;
}

int messages_enqueue(MessagesState* ms, const AppMessage* msg) {
    if (!ms || !msg) return -1;
    if (ms->queue_count >= MESSAGES_QUEUE_MAX) {
        ms->dropped_count++;
        return 0;
    }
    ms->queue[ms->queue_tail] = *msg;
    ms->queue_tail = (ms->queue_tail + 1) % MESSAGES_QUEUE_MAX;
    ms->queue_count++;
    return 1;
}

int messages_dequeue(MessagesState* ms, AppMessage* out) {
    if (!ms || !out || ms->queue_count == 0) return 0;
    *out = ms->queue[ms->queue_head];
    ms->queue_head = (ms->queue_head + 1) % MESSAGES_QUEUE_MAX;
    ms->queue_count--;
    return 1;
}

const AppMessage* messages_peek(MessagesState* ms) {
    if (!ms || ms->queue_count == 0) return NULL;
    return &ms->queue[ms->queue_head];
}

void messages_flush(MessagesState* ms) {
    if (!ms) return;
    memset(ms->queue, 0, sizeof(ms->queue));
    ms->queue_head = 0;
    ms->queue_tail = 0;
    ms->queue_count = 0;
}

MessagesState* messages_module_state(void) {
    return &state;
}

Module* messages_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "messages", &state, messages_init, messages_run, messages_cleanup);
    }
    return &m;
}
