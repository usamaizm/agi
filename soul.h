#ifndef SOUL_H
#define SOUL_H

#include "module.h"
#include "port.h"

#define MAX_PURPOSE 64
#define MAX_VALUES 16

typedef struct {
    char purpose[MAX_PURPOSE];
    float purpose_strength;
    float essence; 
    float authenticity; 
    long existential_moments; 
} SoulState;

void soul_init(void* state);
void soul_run(void* state);
void soul_cleanup(void* state);

void soul_set_purpose(SoulState* s, const char* purpose);
const char* soul_get_purpose(SoulState* s);

/* Real handler (dummy-handler tranche 3): MSG_NOTIFY with the
 * exact text "moment" records one producer-reported existential
 * moment. Purpose, essence, and authenticity are not rewritable
 * by message. Any other type/payload is rejected (-1) with state
 * untouched. */
int soul_handle_message(const Message* msg);

SoulState* soul_module_state(void);
Module* soul_module(void);

#endif