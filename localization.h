#ifndef LOCALIZATION_H
#define LOCALIZATION_H

#include "module.h"
#include "port.h"
#include <stdint.h>
#include <time.h>

#define MAX_LOCALES 32
#define MAX_STRINGS 512
#define MAX_STRING_KEY 64
#define MAX_STRING_VALUE 256
#define MAX_LOCALE_CODE 16
#define MAX_CURRENCY_CODE 4
#define MAX_TIMEZONE 64

typedef enum {
    LC_GENERAL,
    LC_NUMERIC,
    LC_TIME,
    LC_MONETARY,
    LC_MESSAGES,
    LC_ALL
} LocaleCategory;

typedef struct {
    char code[MAX_LOCALE_CODE];
    char language[8];
    char country[8];
    char encoding[16];
    char name[64];
    char timezone[MAX_TIMEZONE];
    char currency_code[MAX_CURRENCY_CODE];
    float currency_rate;
    int first_day_of_week;
    char date_format[32];
    char time_format[32];
    char datetime_format[48];
    int is_rtl;
} Locale;

typedef struct {
    char key[MAX_STRING_KEY];
    char value[MAX_STRING_VALUE];
} LocalizedString;

typedef struct {
    Locale locales[MAX_LOCALES];
    int locale_count;
    int active_locale;
    LocalizedString strings[MAX_STRINGS];
    int string_count;
    char fallback_locale[MAX_LOCALE_CODE];
    int loaded;
    long translation_count;
    float avg_confidence;
} LocalizationState;

void localization_init(void* state);
void localization_run(void* state);
void localization_cleanup(void* state);

int localization_add_locale(LocalizationState* ls, const char* code, const char* language,
                           const char* country, const char* encoding, const char* name);
int localization_set_locale(LocalizationState* ls, const char* code);
Locale* localization_get_locale(LocalizationState* ls, const char* code);
Locale* localization_get_active_locale(LocalizationState* ls);

int localization_add_string(LocalizationState* ls, const char* key, const char* value);
const char* localization_get_string(LocalizationState* ls, const char* key);
int localization_load_strings(LocalizationState* ls, const char* locale_code);

char* localization_format_date(LocalizationState* ls, time_t timestamp, char* buffer, int buffer_size);
char* localization_format_time(LocalizationState* ls, time_t timestamp, char* buffer, int buffer_size);
char* localization_format_number(LocalizationState* ls, double number, char* buffer, int buffer_size);
char* localization_format_currency(LocalizationState* ls, double amount, char* buffer, int buffer_size);

int localization_is_rtl(LocalizationState* ls);
const char* localization_get_currency_symbol(const char* currency_code);

/* Real handler (dummy-handler tranche 7): MSG_NOTIFY text locale
 * code (nonempty, NUL-terminated, < MAX_LOCALE_CODE) activates
 * that locale only if it is already registered; unknown codes
 * reject (-1) with state untouched. No strings are loaded and
 * no confidence is invented. */
int localization_handle_message(const Message* msg);

/* Handler tranche 8: typed MSG_REQUEST commands. SET_LOCALE and
 * LOAD_STRINGS require an already-registered locale code;
 * ADD_STRING records a producer key/value exactly (duplicate key
 * updates, as the API does); QUERY_STRING returns 0 only when
 * the key is actually present (the API's key-fallback is not
 * evidence); QUERY_ACTIVE returns 0 only when code is active.
 * No locale is invented and no confidence is reported. */
#define LOCALIZATION_CMD_MAGIC 0x4c4f4331u /* "LOC1" */
typedef enum {
    LOCALIZATION_CMD_SET_LOCALE = 1,
    LOCALIZATION_CMD_LOAD_STRINGS,
    LOCALIZATION_CMD_ADD_STRING,
    LOCALIZATION_CMD_QUERY_STRING,
    LOCALIZATION_CMD_QUERY_ACTIVE
} LocalizationCmdOp;
typedef struct {
    uint32_t magic;
    int32_t op;                    /* LocalizationCmdOp */
    char code[MAX_LOCALE_CODE];    /* zero-padded; empty for string ops */
    char key[48];                  /* zero-padded; empty for locale ops */
    char value[128];               /* zero-padded; ADD_STRING only */
} LocalizationCmdMsg;

LocalizationState* localization_module_state(void);
Module* localization_module(void);

#endif
