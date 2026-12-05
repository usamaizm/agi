#include "motor.h"
#include "module.h"
#include "knowledge.h"
#include "goal.h"
#include "ai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static MotorState motor_state = {0};

void motor_init(void* state) {
    MotorState* m = (MotorState*)state;
    m->plan_count = 0;
    m->active_plan = -1;
    m->last_update = time(NULL);
}

void motor_add_plan(MotorState* m, const char* desc, float priority, const int* steps_list, int step_count) {
    if (!m || m->plan_count >= MAX_ACTION_PLANS) return;
    
    ActionPlan* p = &m->plans[m->plan_count];
    strncpy(p->description, desc, 63);
    p->description[63] = '\0';
    p->priority = priority;
    p->step_count = step_count;
    for (int i = 0; i < step_count && i < MAX_PLAN_STEPS; i++) {
        p->steps[i] = steps_list[i];
    }
    p->current_step = 0;
    m->plan_count++;
    
    
    for (int i = 0; i < m->plan_count - 1; i++) {
        for (int j = 0; j < m->plan_count - i - 1; j++) {
            if (m->plans[j].priority < m->plans[j+1].priority) {
                ActionPlan temp = m->plans[j];
                m->plans[j] = m->plans[j+1];
                m->plans[j+1] = temp;
            }
        }
    }
}

void motor_execute_current_plan(MotorState* m, SystemContext* ctx) {
    if (!m || m->plan_count == 0) return;
    
    if (m->active_plan < 0 || m->active_plan >= m->plan_count) {
        m->active_plan = 0; 
    }
    
    ActionPlan* plan = &m->plans[m->active_plan];
    if (plan->current_step >= plan->step_count) {
        
        m->active_plan = (m->active_plan + 1) % m->plan_count;
        if (m->active_plan == 0) {
            
            for (int i = 0; i < m->plan_count; i++) {
                m->plans[i].current_step = 0;
            }
        }
        plan = &m->plans[m->active_plan];
    }
    
    
    int module_id = plan->steps[plan->current_step];
    emit_action(ctx, 1, 0.5f * (plan->current_step + 1) / plan->step_count, module_id);
    
    plan->current_step++;
    m->last_update = time(NULL);
}

void motor_run(void* state) {
    MotorState* m = (MotorState*)state;
    SystemContext* ctx = agi_context();
    if (!m || !ctx) return;
    
    KnowledgeState* k = knowledge_module_state();
    GoalState* g = goal_module_state();
    AIState* ai = ai_module_state();
    
    
    if (rand() % 100 < 10) { 
        
        m->plan_count = 0;
        
        
        if (k && k->fact_count < 20) {
            int steps1[] = {7, 8}; 
            motor_add_plan(m, "Gather sensory data", 0.9f, steps1, 2);
        }
        
        
        if (ai && ai->total_error > 1.0f) {
            int steps2[] = {3, 6, 10}; 
            motor_add_plan(m, "Intensive learning cycle", 0.8f, steps2, 3);
        }
        
        
        int steps3[] = {4, 6}; 
        motor_add_plan(m, "Reasoning stimulation", 0.7f, steps3, 2);
        
        
        int steps4[] = {-1, -2, -3}; 
        motor_add_plan(m, "Full system exploration", 0.5f, steps4, 3);
    }
    
    
    motor_execute_current_plan(m, ctx);
}

void motor_cleanup(void* state) {
    (void)state;
}

MotorState* motor_module_state(void) {
    return &motor_state;
}

Module* motor_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "motor", &motor_state, motor_init, motor_run, motor_cleanup);
    }
    return &m;
}