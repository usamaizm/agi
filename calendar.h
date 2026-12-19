#ifndef CALENDAR_H
#define CALENDAR_H

#include "module.h"
#include "port.h"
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
    CalendarDate current_date;  /* real local date, refreshed on tick */
    float time_scale;           /* 1.0: wall date is never scaled */
    time_t last_update;         /* wall time of last refresh */
} CalendarState;

void calendar_init(void* state);
void calendar_run(void* state);
void calendar_cleanup(void* state);

/* Append one event exactly (hour/minute 0). Invalid dates,
 * empty or over-long descriptions, and a full table reject
 * (-1) with state untouched instead of truncating. */
int calendar_add_event(CalendarState* cs, const char* desc, int year, int month, int day, int priority);
int calendar_get_events(CalendarState* cs, CalendarEvent* out, int max, int year, int month);
/* Refresh current_date from the real local clock. Ticking
 * invents no date: no scaled minutes, no 30-day months. */
void calendar_tick(CalendarState* cs);
const char* calendar_format_date(CalendarState* cs);

/* Binary MSG_NOTIFY payload for calendar_handle_message. */
typedef struct {
    int year;                          /* >= 1970, as reported */
    int month;                         /* 1..12 */
    int day;                           /* 1..days in month */
    int hour;                          /* 0..23 */
    int minute;                        /* 0..59 */
    int priority;                      /* as reported */
    char description[EVENT_TEXT_MAX];  /* nonempty, NUL-terminated,
                                          zero padding after NUL */
} CalendarEventMsg;

/* Real handler (dummy-handler tranche 12): MSG_NOTIFY
 * CalendarEventMsg appends the event exactly and uncompleted.
 * Unknown types and malformed payloads reject (-1) with state
 * untouched. */
int calendar_handle_message(const Message* msg);

CalendarState* calendar_module_state(void);
Module* calendar_module(void);

#endif
