#ifndef HEART_H
#define HEART_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_HEART_INTUITIONS 16

typedef struct {
    char intuition[128];
    float clarity;
    time_t timestamp;
    float felt_meaning; 
} HeartIntuition;

typedef struct {
    float warmth;      
    float courage;     
    float hope;        
    float love;        
    float peace;       
    HeartIntuition intuitions[MAX_HEART_INTUITIONS];
    int intuition_count;
    time_t last_beat;
} HeartState;

void heart_init(void* state);
void heart_run(void* state);
void heart_cleanup(void* state);

void heart_feel(HeartState* h, const char* intuition, float clarity);
const char* heart_get_intuition(HeartState* h);

/* Binary MSG_NOTIFY payload for heart_handle_message. */
typedef struct {
    char intuition[128]; /* NUL-terminated, zero-padded */
    float clarity;       /* finite, 0..1 */
} HeartIntuitionMsg;

/* Real handler (dummy-handler tranche 3): MSG_NOTIFY with an exact
 * HeartIntuitionMsg records the producer-reported intuition via
 * heart_feel. Warmth/courage/hope/love/peace are not moved by the
 * handler. Any other type/size, malformed text field,
 * non-finite/out-of-range clarity, or a full table is rejected
 * (-1) with state untouched. */
int heart_handle_message(const Message* msg);

HeartState* heart_module_state(void);
Module* heart_module(void);

#endif