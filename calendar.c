#include "calendar.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static CalendarState state = {0};

void calendar_init(void* st) {
    CalendarState* cs = (CalendarState*)st;
    memset(cs, 0, sizeof(CalendarState));
    cs->time_scale = 1.0f;
    cs->current_date.year = 2025;
    cs->current_date.month = 1;
    cs->current_date.day = 1;
    cs->last_update = time(NULL);
}

void calendar_run(void* st) {
    CalendarState* cs = (CalendarState*)st;
    calendar_tick(cs);
}

void calendar_cleanup(void* st) {
    (void)st;
}

int calendar_add_event(CalendarState* cs, const char* desc, int year, int month, int day, int priority) {
    if (!cs || !desc || cs->event_count >= MAX_EVENTS) return -1;
    CalendarEvent* e = &cs->events[cs->event_count++];
    e->date.year = year;
    e->date.month = month;
    e->date.day = day;
    strncpy(e->description, desc, EVENT_TEXT_MAX - 1);
    e->description[EVENT_TEXT_MAX - 1] = '\0';
    e->priority = priority;
    e->completed = 0;
    return 0;
}

int calendar_get_events(CalendarState* cs, CalendarEvent* out, int max, int year, int month) {
    if (!cs || !out) return 0;
    int n = 0;
    for (int i = 0; i < cs->event_count && n < max; i++) {
        CalendarEvent* e = &cs->events[i];
        if (e->date.year == year && e->date.month == month) {
            out[n++] = *e;
        }
    }
    return n;
}

void calendar_tick(CalendarState* cs) {
    if (!cs) return;
    time_t now = time(NULL);
    time_t elapsed = now - cs->last_update;
    if (elapsed <= 0) return;

    int total_minutes = (int)(elapsed * cs->time_scale);
    cs->current_date.minute += total_minutes;
    while (cs->current_date.minute >= 60) {
        cs->current_date.minute -= 60;
        cs->current_date.hour++;
    }
    while (cs->current_date.hour >= 24) {
        cs->current_date.hour -= 24;
        cs->current_date.day++;
    }
    while (cs->current_date.day > 30) {
        cs->current_date.day -= 30;
        cs->current_date.month++;
    }
    while (cs->current_date.month > 12) {
        cs->current_date.month -= 12;
        cs->current_date.year++;
    }

    for (int i = 0; i < cs->event_count; i++) {
        CalendarEvent* e = &cs->events[i];
        if (!e->completed &&
            e->date.year == cs->current_date.year &&
            e->date.month == cs->current_date.month &&
            e->date.day == cs->current_date.day) {
            printf("[Calendar] Event today: %s\n", e->description);
        }
    }

    cs->last_update = now;
}

const char* calendar_format_date(CalendarState* cs) {
    if (!cs) return "";
    static char buf[32];
    snprintf(buf, 31, "%04d-%02d-%02d", cs->current_date.year, cs->current_date.month, cs->current_date.day);
    return buf;
}

CalendarState* calendar_module_state(void) {
    return &state;
}

Module* calendar_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "calendar", &state, calendar_init, calendar_run, calendar_cleanup);
    }
    return &m;
}
