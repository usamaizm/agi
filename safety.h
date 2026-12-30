#ifndef SAFETY_H
#define SAFETY_H

/*
 * safety.h — configurable safety policy and explicit check/enforcement APIs.
 * These APIs are not a system-wide boundary until all relevant operations
 * call them; the CLI must state that limitation.
 */

#include "module.h"
#include "port.h"
#include <time.h>
#include "cognition.h"
#include <stdbool.h>

typedef struct {
    bool enabled;
    float change_cap;
    float max_curiosity;
    float max_learning_rate;
    int max_relations;
    int max_concepts;
    int max_hypotheses;
    int changes_this_cycle;
    time_t last_violation_time;
    int violations;
    bool allow_self_modification;
    bool allow_network_access;
    bool allow_file_write;
} SafetyState;

void safety_init(void* state);
void safety_run(void* state);
void safety_cleanup(void* state);

bool safety_check(SafetyState* s, const char* action);
void safety_log_violation(SafetyState* s, const char* reason);
void safety_set_cap(SafetyState* s, float cap);
void safety_enforce_cognition(SafetyState* s, Cognition* cog);

/* Real handler (dummy-handler tranche 4): MSG_REQUEST with exact
 * NUL-terminated action text asks safety_check; 0 means allowed,
 * -1 means blocked or malformed (fail-closed). A blocked action
 * records a violation, as safety_check already does; the handler
 * changes no policy, cap, or permission. A well-formed query is
 * answered with a SafetyCommandReplyMsg MSG_RESPONSE echoing
 * the request's correlation id (allowed 1/0, violations after
 * the check), whether allowed or blocked. Any other type or
 * malformed text is rejected (-1) with state untouched and no
 * reply. */
typedef struct { int allowed; int violations; } SafetyCommandReplyMsg;
int safety_handle_message(const Message* msg);

SafetyState* safety_module_state(void);
Module* safety_module(void);

#endif
