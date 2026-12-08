#include "event.h"
#include "context.h"
#include <time.h>
#include <string.h>
#include <stdlib.h>

void event_init(void* state) {
    EventState* es = (EventState*)state;
    es->event_count = 0;
    es->last_id = 0;
}

void event_run(void* state) {
    EventState* es = (EventState*)state;
    SystemContext* ctx = agi_context();
    if (!es || !ctx) return;
    if (es->event_count > 0 && rand() % 100 < 10) {
        emit_action(ctx, ACTION_REWARD, 0.03f, 0);
    }
}

void event_cleanup(void* state) {
    (void)state;
}

int event_create(EventState* es, int type, const char* source, void* data, int data_size) {
    (void)type;
    (void)source;
    (void)data;
    (void)data_size;
    if (!es) return -1;
    es->event_count++;
    es->last_id++;
    return es->last_id;
}

int event_fire(EventState* es, int id) {
    if (!es) return -1;
    if (id <= 0) return -1;
    es->event_count++;
    return 0;
}

int event_get_type(EventState* es, int id) {
    (void)es;
    (void)id;
    return 0;
}

void event_reset(EventState* es) {
    if (!es) return;
    es->event_count = 0;
    es->last_id = 0;
}

static EventState state = {0};

EventState* event_module_state(void) {
    return &state;
}

Module* event_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "event", &state, event_init, event_run, event_cleanup);
    }
    return &m;
}
