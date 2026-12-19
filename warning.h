#ifndef WARNING_H
#define WARNING_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_WARNING_LEN 128
#define WARNING_LEVEL_LOW 1
#define WARNING_LEVEL_MEDIUM 2
#define WARNING_LEVEL_HIGH 3
#define WARNING_LEVEL_CRITICAL 4

typedef struct {
    char message[MAX_WARNING_LEN];
    int level;
    time_t issued;
} Warning;

typedef struct {
    Warning current;
    int has_warning;
    int warning_level;
    time_t last_warning;
    int warnings_issued;
} WarningState;

void warning_init(void* state);
void warning_run(void* state);
void warning_cleanup(void* state);

/* Issue rejects (-1) on invalid input or while a warning is
 * already current: a warning is never silently replaced or
 * truncated, and ticking never expires one. */
int warning_issue(WarningState* w, const char* message, int level);
void warning_clear(WarningState* w);
int warning_get_level(WarningState* w);
const char* warning_get_message(WarningState* w);

/* Binary MSG_NOTIFY payload for warning_handle_message. */
typedef struct {
    char message[MAX_WARNING_LEN]; /* zero-padded, non-empty */
    int32_t level;  /* WARNING_LEVEL_LOW..WARNING_LEVEL_CRITICAL */
    int64_t issued; /* >= 0, producer-reported seconds */
} WarningIssueMsg;

/* Real handler (dummy-handler tranche 15): MSG_NOTIFY
 * WarningIssueMsg records one producer-reported warning
 * exactly; while a warning is current it rejects instead of
 * silently replacing it. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
int warning_handle_message(const Message* msg);

WarningState* warning_module_state(void);
Module* warning_module(void);

#endif
