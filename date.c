#include "date.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static DateState date_state = {0};

static const char* day_names[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

static const int days_per_month[] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

int date_is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int date_days_in_month(int month, int year) {
    if (month < 1 || month > 12) return 0;
    if (month == 2 && date_is_leap_year(year)) return 29;
    return days_per_month[month - 1];
}

static int valid_ymd(int year, int month, int day) {
    return year >= 1970 && day >= 1 &&
           day <= date_days_in_month(month, year);
}

void date_init(void* state) {
    DateState* d = (DateState*)state;
    if (!d) return;
    memset(d, 0, sizeof(*d));
    d->timestamp = time(NULL);
    d->current = date_now();
    d->epoch.year = 1970;
    d->epoch.month = 1;
    d->epoch.day = 1;
    d->epoch.day_of_week = date_day_of_week(1970, 1, 1);
    d->epoch.day_of_year = 1;
    d->last_update = d->current;
    /* Timezone unreported until a producer declares it; claiming
     * UTC while date_now() reads system local time would lie. */
    d->timezone_offset = 0;
    d->dst_active = 0;
    d->timezone_name[0] = '\0';
}

int date_day_of_week(int year, int month, int day) {
    if (!valid_ymd(year, month, day)) return -1;
    int m = month;
    int y = year;
    if (m < 3) {
        m += 12;
        y--;
    }
    int k = y % 100;
    int j = y / 100;
    int h = (day + (13 * (m + 1)) / 5 + k + k / 4 + j / 4 - 2 * j) % 7;
    if (h < 0) h += 7;
    return ((h + 6) % 7);
}

int date_day_of_year(int year, int month, int day) {
    if (!valid_ymd(year, month, day)) return -1;
    int doy = 0;
    for (int m = 1; m < month; m++) {
        doy += date_days_in_month(m, year);
    }
    return doy + day;
}

static DateTime from_tm(const struct tm* tm_info) {
    DateTime dt;
    memset(&dt, 0, sizeof(dt));
    if (!tm_info) return dt;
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

DateTime date_now(void) {
    time_t now = time(NULL);
    return from_tm(localtime(&now));
}

time_t date_to_timestamp(DateTime dt) {
    if (!valid_ymd(dt.year, dt.month, dt.day) ||
        dt.hour < 0 || dt.hour > 23 ||
        dt.minute < 0 || dt.minute > 59 ||
        dt.second < 0 || dt.second > 60) {
        return (time_t)-1;
    }
    struct tm tm_info;
    memset(&tm_info, 0, sizeof(tm_info));
    tm_info.tm_year = dt.year - 1900;
    tm_info.tm_mon = dt.month - 1;
    tm_info.tm_mday = dt.day;
    tm_info.tm_hour = dt.hour;
    tm_info.tm_min = dt.minute;
    tm_info.tm_sec = dt.second;
    tm_info.tm_isdst = -1;
    return mktime(&tm_info);
}

DateTime date_from_timestamp(time_t ts) {
    return from_tm(localtime(&ts));
}

const char* date_format(DateTime dt, char* buffer, int size) {
    if (!buffer || size < 32) return NULL;
    snprintf(buffer, (size_t)size, "%04d-%02d-%02d %02d:%02d:%02d",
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
    if (!d) return;
    d->timestamp = time(NULL);
    d->current = date_now();
    d->last_update = d->current;
}

void date_cleanup(void* state) {
    DateState* d = (DateState*)state;
    if (d) {
        char buffer[32];
        date_format(d->current, buffer, sizeof(buffer));
        printf("[Date] Session date: %s\n", buffer);
        if (d->current.day_of_week >= 0 && d->current.day_of_week <= 6) {
            printf("[Date] Day of week: %s\n",
                   day_names[d->current.day_of_week]);
        }
        printf("[Date] Day of year: %d\n", d->current.day_of_year);
    }
}

static int date_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(DateCmdMsg)) return -1;
    DateCmdMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != DATE_CMD_MAGIC) return -1;
    if (cmd.op == DATE_CMD_REFRESH) {
        if (cmd.year != 0 || cmd.month != 0 || cmd.day != 0) return -1;
        date_run(&date_state);
        return date_state.current.year >= 1970 ? 0 : -1;
    }
    if (cmd.op == DATE_CMD_QUERY_LEAP_YEAR) {
        if (cmd.year < 1970 || cmd.month != 0 || cmd.day != 0)
            return -1;
        return date_is_leap_year(cmd.year) ? 0 : -1;
    }
    if (cmd.op != DATE_CMD_VALIDATE) return -1;
    return valid_ymd(cmd.year, cmd.month, cmd.day) &&
           date_day_of_week(cmd.year, cmd.month, cmd.day) >= 0
               ? 0 : -1;
}

int date_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST)
        return date_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(DateTimezoneMsg)) {
        return -1;
    }
    DateTimezoneMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (payload.timezone_offset < -43200 ||
        payload.timezone_offset > 50400 ||
        (payload.dst_active != 0 && payload.dst_active != 1)) {
        return -1;
    }
    const char* nul = memchr(payload.timezone_name, '\0',
                             sizeof(payload.timezone_name));
    if (!nul || nul == payload.timezone_name) return -1;
    for (const char* p = nul + 1;
         p < payload.timezone_name + sizeof(payload.timezone_name); p++) {
        if (*p != '\0') return -1;
    }
    date_state.timezone_offset = (long)payload.timezone_offset;
    date_state.dst_active = payload.dst_active;
    safe_strcpy(date_state.timezone_name, payload.timezone_name,
                sizeof(date_state.timezone_name));
    return 0;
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
