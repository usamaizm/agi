#ifndef EVENT_LOG_H
#define EVENT_LOG_H

#include "event.h"

#define EVENT_LOG_MAX_EVENTS 128

typedef struct {
    Event buffer[EVENT_LOG_MAX_EVENTS];
    int head;
    int tail;
    int count;
    int max_entries;
    int total_logged;
    int warnings;
} EventLogState;

void event_log_init(void* state);
void event_log_run(void* state);
void event_log_cleanup(void* state);

int event_log_push(EventLogState* els, int type, const char* source, void* data, int size);
int event_log_query(EventLogState* els, int type, Event* out, int max);
void event_log_clear(EventLogState* els);
int event_log_get_total(EventLogState* els);

EventLogState* event_log_module_state(void);
Module* event_log_module(void);

#endif
