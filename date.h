#ifndef DATE_H
#define DATE_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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
    long timezone_offset;     /* producer-reported; 0 until reported */
    int dst_active;           /* producer-reported 0/1 */
    char timezone_name[16];   /* producer-reported; empty until reported */
} DateState;

void date_init(void* state);
void date_run(void* state);
void date_cleanup(void* state);

/* System local time, exactly as the OS reports it. The
 * producer-reported timezone declaration above is recorded
 * state; it is never silently applied here. */
DateTime date_now(void);
int date_days_in_month(int month, int year);
int date_is_leap_year(int year);
/* -1 for an invalid date instead of a normalized guess. */
int date_day_of_week(int year, int month, int day);
int date_day_of_year(int year, int month, int day);
/* (time_t)-1 for invalid fields instead of mktime normalization. */
time_t date_to_timestamp(DateTime dt);
/* Zeroed DateTime when the OS cannot represent ts. */
DateTime date_from_timestamp(time_t ts);
const char* date_format(DateTime dt, char* buffer, int size);
int date_compare(DateTime a, DateTime b);

/* Binary MSG_NOTIFY payload for date_handle_message. */
typedef struct {
    int64_t timezone_offset;  /* seconds, -43200..50400 */
    int dst_active;           /* exactly 0 or 1 */
    char timezone_name[16];   /* nonempty, NUL-terminated,
                                 zero padding after NUL */
} DateTimezoneMsg;

/* Real handler (dummy-handler tranche 12): MSG_NOTIFY
 * DateTimezoneMsg records the producer's timezone declaration
 * exactly and applies nothing. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
#define DATE_CMD_MAGIC 0x44415431u
typedef enum { DATE_CMD_REFRESH=1, DATE_CMD_VALIDATE=2,
               DATE_CMD_QUERY_LEAP_YEAR=3 } DateCmdOp;
typedef struct { uint32_t magic; int32_t op; int32_t year;
                 int32_t month; int32_t day; } DateCmdMsg;
/* Tranche 9: MSG_REQUEST refresh (fields zero) / validate-date
 * (0 iff a real date, never normalized) / query-leap-year
 * (0 iff leap; month/day zero). Remote rejects. */
int date_handle_message(const Message* msg);

DateState* date_module_state(void);
Module* date_module(void);

#endif
