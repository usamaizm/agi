#include "calendar.h"
#include "memory_safety.h"
#include <string.h>
#include <stdio.h>
#include <time.h>

static CalendarState state = {0};

static int days_in_month(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    if (month == 2 &&
        ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) {
        return 29;
    }
    return days[month - 1];
}

static int valid_date(int year, int month, int day, int hour, int minute) {
    return year >= 1970 && day >= 1 && day <= days_in_month(year, month) &&
           hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

static void refresh_current(CalendarState* cs, time_t now) {
    struct tm* local = localtime(&now);
    cs->last_update = now;
    if (!local) return;
    cs->current_date.year = local->tm_year + 1900;
    cs->current_date.month = local->tm_mon + 1;
    cs->current_date.day = local->tm_mday;
    cs->current_date.hour = local->tm_hour;
    cs->current_date.minute = local->tm_min;
}

void calendar_init(void* st) {
    CalendarState* cs = (CalendarState*)st;
    if (!cs) return;
    memset(cs, 0, sizeof(CalendarState));
    cs->time_scale = 1.0f;
    refresh_current(cs, time(NULL));
}

void calendar_run(void* st) {
    calendar_tick((CalendarState*)st);
}

void calendar_cleanup(void* st) {
    (void)st;
}

static int append_event(CalendarState* cs, const char* desc,
                        int year, int month, int day,
                        int hour, int minute, int priority) {
    if (!cs || !desc || desc[0] == '\0' ||
        strlen(desc) >= EVENT_TEXT_MAX ||
        !valid_date(year, month, day, hour, minute) ||
        cs->event_count >= MAX_EVENTS) {
        return -1;
    }
    CalendarEvent* e = &cs->events[cs->event_count];
    memset(e, 0, sizeof(*e));
    e->date.year = year;
    e->date.month = month;
    e->date.day = day;
    e->date.hour = hour;
    e->date.minute = minute;
    safe_strcpy(e->description, desc, sizeof(e->description));
    e->priority = priority;
    e->completed = 0;
    cs->event_count++;
    return 0;
}

int calendar_add_event(CalendarState* cs, const char* desc, int year, int month, int day, int priority) {
    return append_event(cs, desc, year, month, day, 0, 0, priority);
}

int calendar_get_events(CalendarState* cs, CalendarEvent* out, int max, int year, int month) {
    if (!cs || !out || max <= 0) return 0;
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
    refresh_current(cs, time(NULL));
}

const char* calendar_format_date(CalendarState* cs) {
    if (!cs) return "";
    static char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d",
             cs->current_date.year, cs->current_date.month,
             cs->current_date.day);
    return buf;
}

int calendar_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(CalendarEventMsg)) {
        return -1;
    }
    CalendarEventMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    const char* nul = memchr(payload.description, '\0', EVENT_TEXT_MAX);
    if (!nul || nul == payload.description) return -1;
    for (const char* p = nul + 1;
         p < payload.description + EVENT_TEXT_MAX; p++) {
        if (*p != '\0') return -1;
    }
    return append_event(&state, payload.description, payload.year,
                        payload.month, payload.day, payload.hour,
                        payload.minute, payload.priority);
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
