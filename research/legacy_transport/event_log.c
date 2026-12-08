#include "event_log.h"
#include "context.h"
#include <string.h>
#include <time.h>
#include <stdlib.h>

void event_log_init(void* state) {
    EventLogState* els = (EventLogState*)state;
    memset(els->buffer, 0, sizeof(els->buffer));
    els->head = 0;
    els->tail = 0;
    els->count = 0;
    els->max_entries = EVENT_LOG_MAX_EVENTS;
    els->total_logged = 0;
    els->warnings = 0;
}

void event_log_run(void* state) {
    EventLogState* els = (EventLogState*)state;
    SystemContext* ctx = agi_context();
    if (!els || !ctx) return;
    if (els->total_logged > 0 && rand() % 100 < 10) {
        emit_action(ctx, ACTION_REWARD, 0.01f, 0);
    }
}

void event_log_cleanup(void* state) {
    (void)state;
}

int event_log_push(EventLogState* els, int type, const char* source, void* data, int size) {
    if (!els || !source) return -1;

    if (els->count >= els->max_entries) {
        els->head = (els->head + 1) % els->max_entries;
        els->count--;
        els->warnings++;
    }

    Event* e = &els->buffer[els->tail];
    e->id = els->total_logged + 1;
    e->type = type;
    strncpy(e->source, source, sizeof(e->source) - 1);
    e->source[sizeof(e->source) - 1] = '\0';
    e->timestamp = time(NULL);
    e->data = data;
    e->data_size = size;
    e->handled = 0;

    els->tail = (els->tail + 1) % els->max_entries;
    els->count++;
    els->total_logged++;

    return e->id;
}

int event_log_query(EventLogState* els, int type, Event* out, int max) {
    if (!els || !out || max <= 0) return 0;
    int found = 0;
    for (int i = 0; i < els->count && found < max; i++) {
        int idx = (els->head + i) % els->max_entries;
        if (type == 0 || els->buffer[idx].type == type) {
            out[found++] = els->buffer[idx];
        }
    }
    return found;
}

void event_log_clear(EventLogState* els) {
    if (!els) return;
    memset(els->buffer, 0, sizeof(els->buffer));
    els->head = 0;
    els->tail = 0;
    els->count = 0;
}

int event_log_get_total(EventLogState* els) {
    return els ? els->total_logged : 0;
}

static EventLogState state = {0};

EventLogState* event_log_module_state(void) {
    return &state;
}

Module* event_log_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "event_log", &state, event_log_init, event_log_run, event_log_cleanup);
    }
    return &m;
}
