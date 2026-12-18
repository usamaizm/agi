#ifndef MOTOR_H
#define MOTOR_H

#include "module.h"
#include "port.h"
#include <time.h>

#define MAX_ACTION_PLANS 16
#define MAX_PLAN_STEPS 8

typedef struct {
    char description[64];
    float priority;
    int steps[MAX_PLAN_STEPS]; 
    int step_count;
    int current_step;
} ActionPlan;

typedef struct {
    int plan_count;
    ActionPlan plans[MAX_ACTION_PLANS];
    int active_plan;
    time_t last_update;
} MotorState;

/* In-memory action-plan bookkeeping only; no physical actuator is connected. */
void motor_init(void* state);
void motor_run(void* state);
void motor_cleanup(void* state);

void motor_add_plan(MotorState* m, const char* desc, float priority, const int* steps, int step_count);
void motor_execute_current_plan(MotorState* m, SystemContext* ctx);

/* Real handler (dummy-handler tranche 1): MSG_NOTIFY carrying the
 * exact command "advance" advances the current in-memory plan one
 * step. No actuator is connected. No plan, or any other
 * type/payload, is rejected with state untouched. */
int motor_handle_message(const Message* msg);

MotorState* motor_module_state(void);
Module* motor_module(void);

#endif