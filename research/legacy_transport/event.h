#ifndef EVENT_H
#define EVENT_H

#include "module.h"

typedef struct {
    int id;
    int type;
    char source[32];
    long timestamp;
    void* data;
    int data_size;
    int handled;
} Event;

typedef struct {
    int event_count;
    int last_id;
} EventState;

void event_init(void* state);
void event_run(void* state);
void event_cleanup(void* state);

int event_create(EventState* es, int type, const char* source, void* data, int data_size);
int event_fire(EventState* es, int id);
int event_get_type(EventState* es, int id);
void event_reset(EventState* es);

EventState* event_module_state(void);
Module* event_module(void);

#endif
