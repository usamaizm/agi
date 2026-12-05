#include "date.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif

static DateState date_state = {0};

static const char* day_names[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

static const char* month_names[] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

static const int days_per_month[] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

void date_init(void* state) {
    DateState* d = (DateState*)state;
    d->timestamp = time(NULL);
    d->current = date_now();
    d->epoch.year = 1970;
    d->epoch.month = 1;
    d->epoch.day = 1;
    d->epoch.hour = 0;
    d->epoch.minute = 0;
    d->epoch.second = 0;
    d->last_update = d->current;
    d->timezone_offset = 0;
    d->dst_active = 0;
    strcpy(d->timezone_name, "UTC");
    printf("[Date] Module initialized: %s\n", month_names[d->current.month - 1]);
}

int date_is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int date_days_in_month(int month, int year) {
    if (month < 1 || month > 12) return 0;
    if (month == 2 && date_is_leap_year(year)) return 29;
    return days_per_month[month - 1];
}

int date_day_of_week(int year, int month, int day) {
    int m = month;
    int y = year;
    if (m < 3) {
        m += 12;
        y--;
    }
    int k = y % 100;
    int j = y / 100;
    int h = (day + (13 * (m + 1)) / 5 + k + k / 4 + j / 4 - 2 * j) % 7;
    return ((h + 6) % 7);
}

int date_day_of_year(int year, int month, int day) {
    int doy = 0;
    for (int m = 1; m < month; m++) {
        doy += date_days_in_month(m, year);
    }
    return doy + day;
}

DateTime date_now(void) {
    DateTime dt;
    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);

    dt.year = tm_info->tm_year + 1900;
    dt.month = tm_info->tm_mon + 1;
    dt.day = tm_info->tm_mday;
    dt.hour = tm_info->tm_hour;
    dt.minute = tm_info->tm_min;
    dt.second = tm_info->tm_sec;
    dt.day_of_week = tm_info->tm_wday;
    dt.day_of_year = tm_info->tm_yday + 1;
    dt.is_leap_year = date_is_leap_year(dt.year);

    return dt;
}

long date_to_timestamp(DateTime dt) {
    struct tm tm_info;
    tm_info.tm_year = dt.year - 1900;
    tm_info.tm_mon = dt.month - 1;
    tm_info.tm_mday = dt.day;
    tm_info.tm_hour = dt.hour;
    tm_info.tm_min = dt.minute;
    tm_info.tm_sec = dt.second;
    tm_info.tm_isdst = -1;

    return (long)mktime(&tm_info);
}

DateTime date_from_timestamp(long ts) {
    DateTime dt;
    time_t t = (time_t)ts;
    struct tm* tm_info = localtime(&t);

    dt.year = tm_info->tm_year + 1900;
    dt.month = tm_info->tm_mon + 1;
    dt.day = tm_info->tm_mday;
    dt.hour = tm_info->tm_hour;
    dt.minute = tm_info->tm_min;
    dt.second = tm_info->tm_sec;
    dt.day_of_week = tm_info->tm_wday;
    dt.day_of_year = tm_info->tm_yday + 1;
    dt.is_leap_year = date_is_leap_year(dt.year);

    return dt;
}

const char* date_format(DateTime dt, char* buffer, int size) {
    if (!buffer || size < 32) return NULL;
    snprintf(buffer, size, "%04d-%02d-%02d %02d:%02d:%02d",
             dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
    return buffer;
}

int date_compare(DateTime a, DateTime b) {
    if (a.year != b.year) return a.year - b.year;
    if (a.month != b.month) return a.month - b.month;
    if (a.day != b.day) return a.day - b.day;
    if (a.hour != b.hour) return a.hour - b.hour;
    if (a.minute != b.minute) return a.minute - b.minute;
    return a.second - b.second;
}

void date_run(void* state) {
    DateState* d = (DateState*)state;
    SystemContext* ctx = agi_context();
    if (!d || !ctx) return;

    d->timestamp = time(NULL);
    d->current = date_now();

    if (d->current.day != d->last_update.day) {
        emit_action(ctx, 1, 0.1f, 105);
    }

    if (d->current.hour == 0 && d->current.minute == 0 && d->current.second == 0) {
        emit_action(ctx, 1, 0.2f, 105);
    }

    d->last_update = d->current;
}

void date_cleanup(void* state) {
    DateState* d = (DateState*)state;
    if (d) {
        char buffer[32];
        date_format(d->current, buffer, sizeof(buffer));
        printf("[Date] Session date: %s\n", buffer);
        printf("[Date] Day of week: %s\n", day_names[d->current.day_of_week]);
        printf("[Date] Day of year: %d\n", d->current.day_of_year);
    }
}

DateState* date_module_state(void) {
    return &date_state;
}

Module* date_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "date", &date_state, date_init, date_run, date_cleanup);
    }
    return &m;
}
