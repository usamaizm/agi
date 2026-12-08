#ifndef FAITH_H
#define FAITH_H

#include "module.h"
#include <time.h>
#include "agi.h"

#define MAX_FAITH_BELIEFS 32
#define MAX_VALUES 16
#define MAX_PURPOSES 8

typedef struct {
    char belief[128];
    float strength;
    time_t last_strengthened;
} FaithBelief;

typedef enum {
    VALUE_TRUTH,
    VALUE_LOVE,
    VALUE_JUSTICE,
    VALUE_WISDOM,
    VALUE_COURAGE,
    VALUE_HUMILITY,
    VALUE_TEMPERANCE,
    VALUE_DILIGENCE
} ValueType;

typedef struct {
    ValueType type;
    char name[32];
    float strength;
    char description[64];
} Value;

typedef struct {
    char purpose[128];
    float importance;
    int active;
    time_t created;
} Purpose;

typedef struct {
    FaithBelief beliefs[MAX_FAITH_BELIEFS];
    int belief_count;
    
    Value values[MAX_VALUES];
    int value_count;
    
    Purpose purposes[MAX_PURPOSES];
    int purpose_count;
    
    float faith_in_self;
    float faith_in_future;
    float hope_level;
    float meaning_found;
    
    time_t last_reflection;
} FaithState;

void faith_init(void* state);
void faith_run(void* state);
void faith_cleanup(void* state);

void faith_believe(FaithState* f, const char* belief, float strength);
float faith_query(FaithState* f, const char* belief);
void faith_value(FaithState* f, ValueType type, float strength);
void faith_purpose(FaithState* f, const char* purpose, float importance);
const char* faith_meaning(FaithState* f);

FaithState* faith_module_state(void);
Module* faith_module(void);

#endif