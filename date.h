#ifndef DATE_H
#define DATE_H

#include "module.h"
#include <time.h>

#define MAX_CALENDARS 4

typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    int day_of_week;
    int day_of_year;
    int is_leap_year;
} DateTime;

typedef struct {
    DateTime current;
    DateTime epoch;
    DateTime last_update;
    time_t timestamp;
    long timezone_offset;
    int dst_active;
    char timezone_name[16];
} DateState;

void date_init(void* state);
void date_run(void* state);
void date_cleanup(void* state);

DateTime date_now(void);
int date_days_in_month(int month, int year);
int date_is_leap_year(int year);
int date_day_of_week(int year, int month, int day);
int date_day_of_year(int year, int month, int day);
time_t date_to_timestamp(DateTime dt);
DateTime date_from_timestamp(time_t ts);
const char* date_format(DateTime dt, char* buffer, int size);
int date_compare(DateTime a, DateTime b);

DateState* date_module_state(void);
Module* date_module(void);

#endif
