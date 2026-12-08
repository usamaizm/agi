#ifndef CORE_H
#define CORE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "memory_safety.h"

#define MAX_BELIEFS 64
#define MAX_GOALS 16
#ifndef MAX_PLANS
#define MAX_PLANS 16
#endif
#define MAX_PREDICTIONS 32
#define MAX_OBSERVATIONS 64

typedef struct {
    char statement[128];
    float confidence;
    time_t timestamp;
    int evidence_count;
} Belief;

typedef enum {
    DRIVE_CURIOSITY,
    DRIVE_COMPETENCE,
    DRIVE_AUTONOMY,
    DRIVE_SURVIVAL
} DriveType;

typedef struct {
    DriveType type;
    float intensity;
    float decay_rate;
} Drive;

typedef struct {
    char description[128];
    int active;
    float priority;
    time_t created;
} Goal;

typedef struct {
    char action[64];
    float expected_value;
    int steps_used;
} PlanStep;

typedef struct {
    PlanStep steps[4];
    int step_count;
    float total_value;
    time_t created;
} Plan;

typedef struct {
    char antecedent[32];
    char consequent[32];
    float probability;
    int observation_count;
} CausalLink;

typedef struct {
    char observation[128];
    time_t timestamp;
    float surprise;
} Observation;

typedef struct {
    Belief beliefs[MAX_BELIEFS];
    int belief_count;
    
    Drive drives[4];
    
    Goal goals[MAX_GOALS];
    int goal_count;
    
    Plan plans[MAX_PLANS];
    int plan_count;
    
    CausalLink causal_graph[48];
    int link_count;
    
    Observation observations[MAX_OBSERVATIONS];
    int obs_count;
    int obs_head;
    
    time_t last_thought;
    int thought_count;
    
    float overall_belief_confidence;
    time_t startup_time;
} AGICore;

void core_init(AGICore* core);
void core_think(AGICore* core);
void core_observe(AGICore* core, const char* event);
void core_believe(AGICore* core, const char* statement, float confidence);
void core_infer(AGICore* core);
Plan core_plan(AGICore* core, const char* goal);
void core_motivate(AGICore* core);

#endif