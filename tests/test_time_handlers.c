/* Dummy-handler tranche 12: time-cluster handler contracts.
 * Accept records exactly; unknown types and malformed payloads
 * reject (-1) with state untouched; ticking fabricates no date,
 * event, timezone, or deadline. */
#include "time_module.h"
#include "calendar.h"
#include "date.h"
#include "history.h"
#include "clock.h"
#include "timer.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void test_time(void) {
    time_module_init(time_module_module_state());
    TimeState* t = time_module_module_state();
    assert(t->speed_factor == 1.0f);
    assert(t->start_time > 0);

    TimeSpeedMsg good = {2.5f};
    Message msg = notify(&good, sizeof(good));
    assert(time_module_handle_message(&msg) == 0);
    assert(t->speed_factor == 2.5f);

    const float bad[] = {0.0f, -1.0f, NAN, INFINITY, 2000000.0f};
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        TimeSpeedMsg payload = {bad[i]};
        msg = notify(&payload, sizeof(payload));
        assert(time_module_handle_message(&msg) == -1);
        assert(t->speed_factor == 2.5f);
    }
    msg = notify(&good, sizeof(good) - 1);
    assert(time_module_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(time_module_handle_message(&msg) == -1);
    assert(time_module_handle_message(NULL) == -1);
    assert(t->speed_factor == 2.5f);

    time_t start = t->start_time;
    for (int i = 0; i < 200; i++) time_module_run(t);
    assert(t->tick_count == 200);
    assert(t->start_time == start);
    assert(t->speed_factor == 2.5f);
    assert(t->current_time >= start);
}

static CalendarEventMsg cal_msg(const char* desc) {
    CalendarEventMsg payload;
    memset(&payload, 0, sizeof(payload));
    payload.year = 2026;
    payload.month = 2;
    payload.day = 28;
    payload.hour = 9;
    payload.minute = 30;
    payload.priority = 3;
    strcpy(payload.description, desc);
    return payload;
}

static void test_calendar(void) {
    calendar_init(calendar_module_state());
    CalendarState* cs = calendar_module_state();
    assert(cs->event_count == 0);
    /* Current date is the real local date, not an invented epoch. */
    assert(cs->current_date.year >= 2025);
    assert(cs->current_date.month >= 1 && cs->current_date.month <= 12);
    assert(cs->time_scale == 1.0f);

    CalendarEventMsg good = cal_msg("review");
    Message msg = notify(&good, sizeof(good));
    assert(calendar_handle_message(&msg) == 0);
    assert(cs->event_count == 1);
    assert(cs->events[0].date.year == 2026);
    assert(cs->events[0].date.hour == 9);
    assert(cs->events[0].date.minute == 30);
    assert(cs->events[0].priority == 3);
    assert(cs->events[0].completed == 0);
    assert(strcmp(cs->events[0].description, "review") == 0);

    CalendarEventMsg bad = cal_msg("x");
    bad.month = 2; bad.day = 30;               /* no such date */
    msg = notify(&bad, sizeof(bad));
    assert(calendar_handle_message(&msg) == -1);
    bad = cal_msg("x"); bad.hour = 24;
    msg = notify(&bad, sizeof(bad));
    assert(calendar_handle_message(&msg) == -1);
    bad = cal_msg("x"); bad.year = 1969;
    msg = notify(&bad, sizeof(bad));
    assert(calendar_handle_message(&msg) == -1);
    bad = cal_msg("");
    msg = notify(&bad, sizeof(bad));
    assert(calendar_handle_message(&msg) == -1);
    bad = cal_msg("x"); bad.description[10] = 'y';  /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(calendar_handle_message(&msg) == -1);
    bad = cal_msg("x");
    memset(bad.description, 'a', EVENT_TEXT_MAX);   /* unterminated */
    msg = notify(&bad, sizeof(bad));
    assert(calendar_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(calendar_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_TIMER;
    assert(calendar_handle_message(&msg) == -1);
    assert(cs->event_count == 1);

    /* Explicit API: same contracts, no truncation. */
    assert(calendar_add_event(cs, "leap", 2024, 2, 29, 1) == 0);
    assert(calendar_add_event(cs, "not-leap", 2026, 2, 29, 1) == -1);
    char long_desc[EVENT_TEXT_MAX + 1];
    memset(long_desc, 'a', EVENT_TEXT_MAX);
    long_desc[EVENT_TEXT_MAX] = '\0';
    assert(calendar_add_event(cs, long_desc, 2026, 3, 1, 1) == -1);
    assert(cs->event_count == 2);

    CalendarDate before = cs->current_date;
    for (int i = 0; i < 200; i++) calendar_run(cs);
    assert(cs->event_count == 2);
    assert(cs->current_date.year == before.year);
    assert(cs->current_date.month == before.month);
    assert(cs->current_date.day == before.day);

    while (cs->event_count < MAX_EVENTS) {
        assert(calendar_add_event(cs, "fill", 2026, 3, 1, 0) == 0);
    }
    msg = notify(&good, sizeof(good));
    assert(calendar_handle_message(&msg) == -1);
    assert(cs->event_count == MAX_EVENTS);
}

static void test_date(void) {
    date_init(date_module_state());
    DateState* d = date_module_state();
    assert(d->timezone_name[0] == '\0');   /* unreported, not UTC */
    assert(d->current.year >= 2025);

    DateTimezoneMsg good;
    memset(&good, 0, sizeof(good));
    good.timezone_offset = -28800;
    good.dst_active = 0;
    strcpy(good.timezone_name, "PST");
    Message msg = notify(&good, sizeof(good));
    assert(date_handle_message(&msg) == 0);
    assert(d->timezone_offset == -28800);
    assert(strcmp(d->timezone_name, "PST") == 0);

    DateTimezoneMsg bad = good;
    bad.timezone_offset = 50401;
    msg = notify(&bad, sizeof(bad));
    assert(date_handle_message(&msg) == -1);
    bad = good; bad.dst_active = 2;
    msg = notify(&bad, sizeof(bad));
    assert(date_handle_message(&msg) == -1);
    bad = good; bad.timezone_name[0] = '\0';
    msg = notify(&bad, sizeof(bad));
    assert(date_handle_message(&msg) == -1);
    bad = good; bad.timezone_name[10] = 'x';
    msg = notify(&bad, sizeof(bad));
    assert(date_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(date_handle_message(&msg) == -1);
    assert(d->timezone_offset == -28800);

    /* Helpers reject invalid dates instead of normalizing. */
    assert(date_day_of_week(2026, 2, 30) == -1);
    assert(date_day_of_year(2026, 13, 1) == -1);
    assert(date_day_of_week(1970, 1, 1) == 4);   /* Thursday */
    assert(date_day_of_year(2024, 12, 31) == 366);
    DateTime invalid = {0};
    invalid.year = 2026; invalid.month = 2; invalid.day = 30;
    assert(date_to_timestamp(invalid) == (time_t)-1);

    for (int i = 0; i < 200; i++) date_run(d);
    assert(strcmp(d->timezone_name, "PST") == 0);
    assert(d->timezone_offset == -28800);
}

static HistoryEventMsg hist_msg(const char* desc) {
    HistoryEventMsg payload;
    memset(&payload, 0, sizeof(payload));
    payload.timestamp = 1700000000;
    payload.type = EVENT_LEARNED;
    payload.value = 0.5f;
    payload.source_module = 7;
    strcpy(payload.description, desc);
    return payload;
}

static void test_history(void) {
    history_init(history_module_state());
    HistoryState* h = history_module_state();
    assert(h->event_count == 0);
    assert(h->memory_strength == 0.0f);   /* unmeasured */

    HistoryEventMsg good = hist_msg("learned a thing");
    Message msg = notify(&good, sizeof(good));
    assert(history_handle_message(&msg) == 0);
    assert(h->event_count == 1);
    assert(h->total_learnings == 1);
    assert(h->events[0].timestamp == 1700000000);
    assert(h->events[0].value == 0.5f);
    assert(h->events[0].source_module == 7);
    assert(strcmp(h->events[0].description, "learned a thing") == 0);

    /* Second record appends; it does not overwrite the first. */
    history_record(h, EVENT_THOUGHT, "a thought", 1.0f, 2);
    assert(h->event_count == 2);
    assert(h->total_thoughts == 1);
    assert(strcmp(h->events[0].description, "learned a thing") == 0);
    const char* recent = history_get_recent(h, 2);
    assert(recent && strcmp(recent, "learned a thing | a thought") == 0);
    assert(history_get_significance(h) == 0.5f);

    HistoryEventMsg bad = hist_msg("x");
    bad.type = 8;
    msg = notify(&bad, sizeof(bad));
    assert(history_handle_message(&msg) == -1);
    bad = hist_msg("x"); bad.value = NAN;
    msg = notify(&bad, sizeof(bad));
    assert(history_handle_message(&msg) == -1);
    bad = hist_msg("x"); bad.timestamp = -1;
    msg = notify(&bad, sizeof(bad));
    assert(history_handle_message(&msg) == -1);
    bad = hist_msg("x"); bad.source_module = -1;
    msg = notify(&bad, sizeof(bad));
    assert(history_handle_message(&msg) == -1);
    bad = hist_msg("");
    msg = notify(&bad, sizeof(bad));
    assert(history_handle_message(&msg) == -1);
    bad = hist_msg("x"); bad.description[20] = 'y';
    msg = notify(&bad, sizeof(bad));
    assert(history_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(history_handle_message(&msg) == -1);
    assert(h->event_count == 2);

    /* Ticking synthesizes nothing and decays nothing. */
    for (int i = 0; i < 200; i++) history_run(h);
    assert(h->event_count == 2);
    assert(h->memory_strength == 0.0f);

    while (h->event_count < MAX_HISTORY_EVENTS) {
        history_record(h, EVENT_ACTION, "fill", 0.0f, 1);
    }
    assert(h->total_actions == MAX_HISTORY_EVENTS - 2);
    msg = notify(&good, sizeof(good));
    assert(history_handle_message(&msg) == -1);   /* full: no eviction */
    assert(h->event_count == MAX_HISTORY_EVENTS);
    assert(strcmp(h->events[0].description, "learned a thing") == 0);
}

static void test_clock(void) {
    clock_init(clock_module_state());
    ClockState* c = clock_module_state();
    int64_t before = clock_now_ms();

    ClockSampleMsg good = {0};
    Message msg = notify(&good, sizeof(good));
    assert(clock_handle_message(&msg) == 0);
    assert(c->last_now_ms >= before);
    assert(c->last_now_ms <= clock_now_ms());

    int64_t sampled = c->last_now_ms;
    ClockSampleMsg bad = {1};
    msg = notify(&bad, sizeof(bad));
    assert(clock_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(clock_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_REQUEST;
    assert(clock_handle_message(&msg) == -1);
    assert(c->last_now_ms == sampled);

    for (int i = 0; i < 200; i++) clock_run(c);
    assert(c->last_now_ms >= sampled);
}

static void test_timer(void) {
    PortManager* pm = get_port_manager();
    port_manager_init(pm);
    int port = port_create(pm, "test_time_target");
    assert(port >= 0);
    timer_init(timer_module_state());
    assert(timer_active_count() == 0);

    TimerArmMsg good;
    memset(&good, 0, sizeof(good));
    good.delay_ms = 60000;
    good.port = port;
    good.payload_size = 5;
    memcpy(good.payload, "ping", 5);
    Message msg = notify(&good, sizeof(good));
    assert(timer_handle_message(&msg) == 0);
    assert(timer_active_count() == 1);

    TimerArmMsg periodic;
    memset(&periodic, 0, sizeof(periodic));
    periodic.interval_ms = 60000;
    periodic.port = port;
    msg = notify(&periodic, sizeof(periodic));
    assert(timer_handle_message(&msg) == 0);
    assert(timer_active_count() == 2);

    TimerArmMsg bad = good;
    bad.delay_ms = -1;
    msg = notify(&bad, sizeof(bad));
    assert(timer_handle_message(&msg) == -1);
    bad = good; bad.interval_ms = 1000;      /* ambiguous arm */
    msg = notify(&bad, sizeof(bad));
    assert(timer_handle_message(&msg) == -1);
    bad = good; bad.port = -1;
    msg = notify(&bad, sizeof(bad));
    assert(timer_handle_message(&msg) == -1);
    bad = good; bad.payload_size = TIMER_ARM_PAYLOAD_MAX + 1;
    msg = notify(&bad, sizeof(bad));
    assert(timer_handle_message(&msg) == -1);
    bad = good; bad.payload[10] = 'x';       /* nonzero padding */
    msg = notify(&bad, sizeof(bad));
    assert(timer_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good) - 1);
    assert(timer_handle_message(&msg) == -1);
    msg = notify(&good, sizeof(good));
    msg.type = MSG_TIMER;
    assert(timer_handle_message(&msg) == -1);
    assert(timer_active_count() == 2);

    /* Ticking before the deadline fires nothing. */
    for (int i = 0; i < 200; i++) timer_run(timer_module_state());
    assert(timer_active_count() == 2);
    assert(port_available(pm, port) == 0);

    timer_init(timer_module_state());
    port_manager_destroy(pm);
}

int main(void) {
    test_time();
    test_calendar();
    test_date();
    test_history();
    test_clock();
    test_timer();
    printf("test_time_handlers: OK\n");
    return 0;
}
