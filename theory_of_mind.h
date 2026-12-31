#ifndef THEORY_OF_MIND_H
#define THEORY_OF_MIND_H

#include "module.h"
#include "port.h"
#include <stdint.h>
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
    float rapport;          /* -1 = unreported */
    int interactions;
    time_t last_seen;
} ToMAgent;

typedef struct {
    char name[TOM_AGENT_NAME_MAX];
    ToMAgent agents[TOM_MAX_AGENTS];
    int agent_count;
    int self_index;
    int total_inferences;
    float social_awareness; /* -1 = unreported */
    int cycles;
} ToMState;

void theory_of_mind_init(void* state);
void theory_of_mind_run(void* state);
void theory_of_mind_cleanup(void* state);

/* Registers exactly; an empty or over-long name rejects
 * instead of truncating, a duplicate returns the existing
 * agent, and rapport stays unreported. */
int tom_register_agent(ToMState* ts, const char* name);
/* Records exactly a finite 0..1 confidence; a repeated
 * proposition replaces value/confidence exactly instead of
 * averaging invented increments. */
int tom_add_belief(ToMState* ts, int agent_idx, const char* proposition, ToMBeliefValue value, float confidence);
/* Appends exactly; duplicates and over-long goals reject. */
int tom_add_goal(ToMState* ts, int agent_idx, const char* goal);
const char* tom_get_belief_about(ToMState* ts, int agent_idx, const char* proposition);
/* Refused: second-order inference would fabricate a belief
 * at invented confidence. Records nothing, returns -1. */
int tom_infer_second_order(ToMState* ts, int agent_a, int agent_b, const char* proposition);
/* Exact counts; -1 on NULL. */
int tom_count_beliefs(ToMState* ts);
int tom_count_agents(ToMState* ts);
/* Producer-reported awareness, -1 while unreported. */
float tom_get_awareness(ToMState* ts);

/* Binary MSG_NOTIFY payload: appends the producer-reported
 * agent/belief exactly with awareness/inference/cycle
 * totals. An empty agent name records totals only; a
 * non-empty agent with an empty proposition records the
 * agent only (belief fields must be zero). Rapport and
 * awareness are -1 (unreported) or finite 0..1; a repeated
 * proposition rejects. Nothing is inferred by message. */
typedef struct {
    char agent_name[TOM_AGENT_NAME_MAX];
    char proposition[TOM_BELIEF_TEXT_MAX];
    int32_t value;
    float confidence;
    int64_t acquired;
    float rapport;
    int32_t interactions;
    int64_t last_seen;
    float social_awareness;
    int32_t total_inferences;
    int32_t cycles;
} TheoryOfMindReportMsg;

/* Real handler (dummy-handler tranche 39): MSG_NOTIFY
 * TheoryOfMindReportMsg appends the producer-reported
 * agent/belief exactly. Unknown types and malformed
 * payloads reject (-1) with state untouched. */
#define THEORY_OF_MIND_CMD_MAGIC 0x544f4d31u
typedef enum { THEORY_OF_MIND_CMD_REGISTER_AGENT=1, THEORY_OF_MIND_CMD_ADD_BELIEF=2, THEORY_OF_MIND_CMD_ADD_GOAL=3, THEORY_OF_MIND_CMD_QUERY_BELIEF=4 } TheoryOfMindCmdOp;
typedef struct { uint32_t magic; int32_t op; char agent_name[TOM_AGENT_NAME_MAX]; char text[TOM_BELIEF_TEXT_MAX]; int32_t value; float confidence; } TheoryOfMindCmdMsg;
/* Tranche 6: MSG_REQUEST agent/belief/goal/query; no inference fabricated. */
int theory_of_mind_handle_message(const Message* msg);

ToMState* theory_of_mind_module_state(void);
Module* theory_of_mind_module(void);

#endif
