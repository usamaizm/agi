#ifndef EVENTS_H
#define EVENTS_H

#include "module.h"

/*
 * events — catalog of named event kinds.
 *
 * The event family (2026-12-05 checkup, item 16): event is a single
 * event record, event_bus is the typed event queue, event_log is a
 * ring buffer of recent events. events is the catalog: the set of
 * event kinds the system knows about, each with an occurrence count
 * and last-occurrence timestamp. Register a kind once, record
 * occurrences as they happen, query counts to see what the system
 * has actually been doing.
 */

#define EVENTS_MAX_KINDS 128
#define EVENTS_NAME_MAX 48

typedef struct {
    char name[EVENTS_NAME_MAX];
    long occurrences;
    long last_occurrence;
} EventKind;

typedef struct {
    EventKind kinds[EVENTS_MAX_KINDS];
    int kind_count;
    long total_occurrences;
} EventsState;

void events_init(void* state);
void events_run(void* state);
void events_cleanup(void* state);

int events_register_kind(EventsState* e, const char* name);
int events_record(EventsState* e, const char* name);
long events_count(EventsState* e, const char* name);
int events_kind_count(EventsState* e);

EventsState* events_module_state(void);
Module* events_module(void);

#endif
