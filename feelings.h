#ifndef FEELINGS_H
#define FEELINGS_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_FEELINGS 24

typedef struct {
    char name[32];
    float intensity;
    char cause[64];
    time_t timestamp;
} Feeling;

typedef struct {
    Feeling feelings[MAX_FEELINGS];
    int feeling_count;
    float warmth;
    float comfort;
    float tension;
    time_t last_feeling_time;
} FeelingsState;

void feelings_init(void* state);
void feelings_run(void* state);
void feelings_cleanup(void* state);

void feelings_sense(FeelingsState* f, const char* feeling, float intensity, const char* cause);
const char* feelings_current(FeelingsState* f);
void feelings_decay(FeelingsState* f);

/* Binary MSG_NOTIFY payload for feelings_handle_message. Text
 * fields are NUL-terminated and zero-padded; cause may be empty. */
typedef struct {
    char name[32];
    char cause[64];
    float intensity; /* finite, 0..1 */
} FeelingsSenseMsg;

/* Real handler (dummy-handler tranche 3): MSG_NOTIFY with an exact
 * FeelingsSenseMsg senses the named feeling via feelings_sense
 * (an existing name updates in place). The handler derives no
 * warmth/comfort/tension from it. Any other type/size, malformed
 * text field, non-finite/out-of-range intensity, or a full table
 * with a new name is rejected (-1) with state untouched. */
int feelings_handle_message(const Message* msg);

FeelingsState* feelings_module_state(void);
Module* feelings_module(void);

#endif
