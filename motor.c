#include "motor.h"
#include <string.h>
#include <time.h>

static MotorState motor_state = {0};

void motor_init(void* state) {
    MotorState* m = (MotorState*)state;
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->active_plan = -1;
    m->last_update = time(NULL);
}

void motor_add_plan(MotorState* m, const char* desc, float priority,
                    const int* steps_list, int step_count) {
    if (!m || !desc || !steps_list || step_count <= 0 ||
        step_count > MAX_PLAN_STEPS || m->plan_count >= MAX_ACTION_PLANS) return;

    ActionPlan* p = &m->plans[m->plan_count++];
    memset(p, 0, sizeof(*p));
    strncpy(p->description, desc, sizeof(p->description) - 1);
    p->priority = priority;
    p->step_count = step_count;
    memcpy(p->steps, steps_list, (size_t)step_count * sizeof(steps_list[0]));

    for (int i = 0; i < m->plan_count - 1; i++) {
        for (int j = 0; j < m->plan_count - i - 1; j++) {
            if (m->plans[j].priority < m->plans[j + 1].priority) {
                ActionPlan temp = m->plans[j];
                m->plans[j] = m->plans[j + 1];
                m->plans[j + 1] = temp;
            }
        }
    }
}

void motor_execute_current_plan(MotorState* m, SystemContext* ctx) {
    (void)ctx;
    if (!m || m->plan_count == 0) return;

    if (m->active_plan < 0 || m->active_plan >= m->plan_count)
        m->active_plan = 0;

    ActionPlan* plan = &m->plans[m->active_plan];
    if (plan->step_count <= 0 || plan->step_count > MAX_PLAN_STEPS) return;

    if (plan->current_step >= plan->step_count) {
        m->active_plan = (m->active_plan + 1) % m->plan_count;
        if (m->active_plan == 0) {
            for (int i = 0; i < m->plan_count; i++)
                m->plans[i].current_step = 0;
        }
        plan = &m->plans[m->active_plan];
    }

    /* Advance the in-memory plan only; no actuator is connected. */
    plan->current_step++;
    m->last_update = time(NULL);
}

void motor_run(void* state) {
    MotorState* m = (MotorState*)state;
    if (!m) return;
    /* Only advance plans explicitly supplied by a caller. */
    motor_execute_current_plan(m, NULL);
}

void motor_cleanup(void* state) {
    (void)state;
}

MotorState* motor_module_state(void) {
    return &motor_state;
}

Module* motor_module(void) {
    static Module m = {0};
    if (!m.name[0])
        module_create(&m, "motor", &motor_state, motor_init, motor_run, motor_cleanup);
    return &m;
}

int motor_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_NOTIFY || msg->size != sizeof("advance") ||
        memcmp(msg->data, "advance", sizeof("advance")) != 0) {
        return -1;
    }
    if (motor_state.plan_count <= 0) return -1;
    motor_execute_current_plan(&motor_state, NULL);
    return 0;
}
