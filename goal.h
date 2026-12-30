#ifndef GOAL_H
#define GOAL_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_GOALS 16
#define MAX_SUBGOALS 8
#define GOAL_IMPROVE_AI 1
#define GOAL_LEARN_KNOWLEDGE 2
#define GOAL_REASON_BETTER 3
#define GOAL_OPTIMIZE_SELF 4

typedef enum {
    GOAL_PENDING = 0,
    GOAL_ACTIVE,
    GOAL_COMPLETED,
    GOAL_FAILED,
    GOAL_CANCELLED
} GoalStatus;

typedef struct {
    int id;
    char description[64];
    float priority;
    float progress;
    int subgoals[MAX_SUBGOALS];
    int subgoal_count;
    int completed;
    GoalStatus status;
    time_t created_at;
    time_t last_check;
} Goal;

typedef struct {
    float target;
    float threshold;
    int goal_count;
    Goal goals[MAX_GOALS];
    int current_goal;
    int improvement_cycles;
    float last_score;
} GoalState;

void goal_init(void* state);
void goal_run(void* state);
void goal_cleanup(void* state);

void goal_set_target(GoalState* g, float target);
float goal_progress(GoalState* g, float current);

int goal_create(GoalState* g, int id, const char* desc, float priority);
void goal_add(GoalState* g, int id, const char* desc, float priority);
int goal_activate(GoalState* g, int id);
int goal_complete(GoalState* g, int id);
int goal_fail(GoalState* g, int id);
int goal_cancel(GoalState* g, int id);
void goal_update(GoalState* g, int id, float progress);
void goal_check_and_advance(GoalState* g);
void goal_self_improve(GoalState* g);

/* Fixed-size local command envelope; remote-origin commands are rejected. */
typedef enum { GOAL_COMMAND_CREATE = 1, GOAL_COMMAND_ACTIVATE, GOAL_COMMAND_COMPLETE, GOAL_COMMAND_FAIL, GOAL_COMMAND_CANCEL, GOAL_COMMAND_UPDATE } GoalCommand;
typedef struct { int command; int id; float priority; float progress; char description[64]; } GoalCommandMsg;
/* Reply to a well-formed local command, sent as MSG_RESPONSE
 * echoing the request's correlation id (Message.user_data) when
 * the requester has a port. result is the handler return value
 * (0 accepted, -1 rejected by the goal API); status/progress are
 * the goal's state after the command, status -1 when no such
 * goal exists. Malformed, unknown, and remote-origin commands
 * get no reply. */
typedef struct { int command; int id; int result; int status; float progress; } GoalCommandReplyMsg;
int goal_handle_message(const Message* msg);

GoalState* goal_module_state(void);
Module* goal_module(void);

#endif
