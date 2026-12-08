#ifndef CALENDAR_H
#define CALENDAR_H

#include "module.h"
#include <time.h>

#define MAX_EVENTS 32
#define EVENT_TEXT_MAX 64

typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
} CalendarDate;

typedef struct {
    CalendarDate date;
    char description[EVENT_TEXT_MAX];
    int priority;
    int completed;
} CalendarEvent;

typedef struct {
    CalendarEvent events[MAX_EVENTS];
    int event_count;
    CalendarDate current_date;
    float time_scale;
    time_t last_update;
} CalendarState;

void calendar_init(void* state);
void calendar_run(void* state);
void calendar_cleanup(void* state);

int calendar_add_event(CalendarState* cs, const char* desc, int year, int month, int day, int priority);
int calendar_get_events(CalendarState* cs, CalendarEvent* out, int max, int year, int month);
void calendar_tick(CalendarState* cs);
const char* calendar_format_date(CalendarState* cs);

CalendarState* calendar_module_state(void);
Module* calendar_module(void);

#endif
