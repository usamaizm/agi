#ifndef THEORY_OF_MIND_H
#define THEORY_OF_MIND_H

#include "module.h"
#include <time.h>

#define TOM_MAX_AGENTS 8
#define TOM_AGENT_NAME_MAX 24
#define TOM_MAX_BELIEFS 32
#define TOM_BELIEF_TEXT_MAX 64
#define TOM_MAX_GOALS 8

typedef enum {
    TOM_BELIEF_FALSE,
    TOM_BELIEF_TRUE,
    TOM_BELIEF_UNKNOWN
} ToMBeliefValue;

typedef struct {
    char proposition[TOM_BELIEF_TEXT_MAX];
    ToMBeliefValue value;
    float confidence;
    time_t acquired;
} ToMBelief;

typedef struct {
    char name[TOM_AGENT_NAME_MAX];
    ToMBelief beliefs[TOM_MAX_BELIEFS];
    int belief_count;
    int about_agent_index;
    char goals[TOM_MAX_GOALS][TOM_BELIEF_TEXT_MAX];
    int goal_count;
    float rapport;
    int interactions;
    time_t last_seen;
} ToMAgent;

typedef struct {
    char name[TOM_AGENT_NAME_MAX];
    ToMAgent agents[TOM_MAX_AGENTS];
    int agent_count;
    int self_index;
    int total_inferences;
    float social_awareness;
    int cycles;
} ToMState;

void theory_of_mind_init(void* state);
void theory_of_mind_run(void* state);
void theory_of_mind_cleanup(void* state);

int tom_register_agent(ToMState* ts, const char* name);
int tom_add_belief(ToMState* ts, int agent_idx, const char* proposition, ToMBeliefValue value, float confidence);
int tom_add_goal(ToMState* ts, int agent_idx, const char* goal);
const char* tom_get_belief_about(ToMState* ts, int agent_idx, const char* proposition);
int tom_infer_second_order(ToMState* ts, int agent_a, int agent_b, const char* proposition);
int tom_count_beliefs(ToMState* ts);
int tom_count_agents(ToMState* ts);
float tom_get_awareness(ToMState* ts);

ToMState* theory_of_mind_module_state(void);
Module* theory_of_mind_module(void);

#endif
