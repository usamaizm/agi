#ifndef HEART_H
#define HEART_H

#include "module.h"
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

HeartState* heart_module_state(void);
Module* heart_module(void);

#endif