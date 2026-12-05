#include "message.h"
#include "context.h"
#include "memory_safety.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

static MessageState state = {0};

void message_init(void* s) {
    MessageState* m = (MessageState*)s;
    m->msg_count = 0;
    m->last_id = 0;
}

void message_run(void* s) {
    MessageState* m = (MessageState*)s;
    SystemContext* ctx = agi_context();
    if (!m || !ctx) return;

    if (m->msg_count > 0 && (rand() % 100) < 10) {
        emit_action(ctx, 1, 0.1f, 47);
    }
}

void message_cleanup(void* s) {
    MessageState* m = (MessageState*)s;
    m->msg_count = 0;
    m->last_id = 0;
}

int message_create(const char* src, const char* dst, int type, int payload_size) {
    state.last_id++;
    state.msg_count++;
    AppMessage msg;
    msg.id = state.last_id;
    strncpy(msg.source_port, src ? src : "", sizeof(msg.source_port) - 1);
    msg.source_port[sizeof(msg.source_port) - 1] = '\0';
    strncpy(msg.dest_port, dst ? dst : "", sizeof(msg.dest_port) - 1);
    msg.dest_port[sizeof(msg.dest_port) - 1] = '\0';
    msg.type = type;
    msg.payload_size = payload_size;
    msg.timestamp = time(NULL);
    (void)msg;
    return state.last_id;
}

void message_destroy(AppMessage* msg) {
    if (!msg) return;
    memset(msg, 0, sizeof(AppMessage));
}

MessageState* message_module_state(void) {
    return &state;
}

Module* message_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "message", &state, message_init, message_run, message_cleanup);
    }
    return &m;
}
