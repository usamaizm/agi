#include "events.h"
#include "context.h"
#include <string.h>
#include <time.h>

static EventsState state = {0};

void events_init(void* state_ptr) {
    EventsState* e = (EventsState*)state_ptr;
    if (!e) return;
    memset(e, 0, sizeof(EventsState));
}

void events_run(void* state_ptr) {
    EventsState* e = (EventsState*)state_ptr;
    SystemContext* ctx = agi_context();
    if (!e || !ctx) return;
    if (e->total_occurrences > 0) emit_action(ctx, ACTION_REWARD, 0.01f, 0);
}

void events_cleanup(void* state_ptr) {
    (void)state_ptr;
}

static int events_find(EventsState* e, const char* name) {
    for (int i = 0; i < e->kind_count; i++) {
        if (strcmp(e->kinds[i].name, name) == 0) return i;
    }
    return -1;
}

int events_register_kind(EventsState* e, const char* name) {
    if (!e || !name || !name[0]) return -1;
    int existing = events_find(e, name);
    if (existing >= 0) return existing;
    if (e->kind_count >= EVENTS_MAX_KINDS) return -1;

    EventKind* k = &e->kinds[e->kind_count++];
    strncpy(k->name, name, sizeof(k->name) - 1);
    k->name[sizeof(k->name) - 1] = '\0';
    k->occurrences = 0;
    k->last_occurrence = 0;
    return e->kind_count - 1;
}

int events_record(EventsState* e, const char* name) {
    if (!e || !name) return -1;
    int idx = events_register_kind(e, name);
    if (idx < 0) return -1;
    e->kinds[idx].occurrences++;
    e->kinds[idx].last_occurrence = time(NULL);
    e->total_occurrences++;
    return 0;
}

long events_count(EventsState* e, const char* name) {
    if (!e || !name) return -1;
    int idx = events_find(e, name);
    return idx >= 0 ? e->kinds[idx].occurrences : -1;
}

int events_kind_count(EventsState* e) {
    return e ? e->kind_count : 0;
}

EventsState* events_module_state(void) {
    return &state;
}

Module* events_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "events", &state, events_init, events_run, events_cleanup);
    }
    return &m;
}
