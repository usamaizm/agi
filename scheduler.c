#include "scheduler.h"
#include <string.h>

static SchedulerState state = {0};

void scheduler_init(void* state_ptr) {
    SchedulerState* sch = (SchedulerState*)state_ptr;
    if (!sch) return;
    memset(sch, 0, sizeof(SchedulerState));
}

void scheduler_run(void* state_ptr) {
    SchedulerState* sch = (SchedulerState*)state_ptr;
    if (!sch) return;
    sch->current_tick++;
    scheduler_select(sch);
}

void scheduler_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int scheduler_add(SchedulerState* sch, const char* module_name, int priority, int interval_ticks) {
    if (!sch || !module_name || sch->task_count >= SCHEDULER_MAX_TASKS) return -1;
    SchedulerTask* t = &sch->tasks[sch->task_count++];
    strncpy(t->module_name, module_name, sizeof(t->module_name) - 1);
    t->module_name[sizeof(t->module_name) - 1] = '\0';
    t->priority = priority;
    t->interval_ticks = interval_ticks > 0 ? interval_ticks : 1;
    t->last_tick = 0;
    t->enabled = 1;
    return sch->task_count - 1;
}

const char* scheduler_select(SchedulerState* sch) {
    if (!sch) return NULL;
    int best = -1;
    int best_priority = -2147483647;
    for (int i = 0; i < sch->task_count; i++) {
        SchedulerTask* t = &sch->tasks[i];
        if (!t->enabled) continue;
        if ((sch->current_tick - t->last_tick) < t->interval_ticks) continue;
        if (t->priority > best_priority) {
            best = i;
            best_priority = t->priority;
        }
    }
    if (best < 0) return NULL;
    sch->tasks[best].last_tick = sch->current_tick;
    strncpy(sch->selected_module, sch->tasks[best].module_name, sizeof(sch->selected_module) - 1);
    sch->selected_module[sizeof(sch->selected_module) - 1] = '\0';
    return sch->selected_module;
}

int scheduler_set_enabled(SchedulerState* sch, const char* module_name, int enabled) {
    if (!sch || !module_name) return -1;
    for (int i = 0; i < sch->task_count; i++) {
        if (strcmp(sch->tasks[i].module_name, module_name) == 0) {
            sch->tasks[i].enabled = enabled ? 1 : 0;
            return 0;
        }
    }
    return -1;
}

SchedulerState* scheduler_module_state(void) {
    return &state;
}

Module* scheduler_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "scheduler", &state, scheduler_init, scheduler_run, scheduler_cleanup);
    }
    return &m;
}
