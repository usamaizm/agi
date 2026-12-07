#include "scheduler.h"
#include <math.h>
#include <string.h>

static SchedulerState state = {0};

static double clamp01(double value) {
    if (!isfinite(value) || value < 0.0) return 0.0;
    if (value > 1.0) return 1.0;
    return value;
}

static SchedulerTask* find_task(SchedulerState* sch, const char* name) {
    if (!sch || !name) return NULL;
    for (int i = 0; i < sch->task_count; ++i) {
        if (strcmp(sch->tasks[i].module_name, name) == 0) return &sch->tasks[i];
    }
    return NULL;
}

void scheduler_init(void* state_ptr) {
    SchedulerState* sch = (SchedulerState*)state_ptr;
    if (!sch) return;
    memset(sch, 0, sizeof(*sch));
    sch->policy.urgency_weight = 30.0;
    sch->policy.importance_weight = 20.0;
    sch->policy.novelty_weight = 8.0;
    sch->policy.aging_per_second = 2.0;
    sch->policy.deadline_weight = 35.0;
    sch->policy.cost_weight = 10.0;
    sch->policy.deadline_horizon_ms = 30000;
    sch->score_policy = scheduler_default_score;
}

void scheduler_run(void* state_ptr) {
    /* Compatibility hook only. Event-driven consumers submit work and
     * call scheduler_next_work() when they have dispatch capacity. */
    SchedulerState* sch = (SchedulerState*)state_ptr;
    if (!sch) return;
    sch->current_tick++;
    (void)scheduler_select(sch);
}

void scheduler_cleanup(void* state_ptr) {
    (void)state_ptr;
}

int scheduler_add(SchedulerState* sch, const char* module_name, int priority, int interval_ticks) {
    if (!sch || !module_name || !module_name[0] ||
        strlen(module_name) >= SCHEDULER_NAME_MAX || sch->task_count >= SCHEDULER_MAX_TASKS)
        return -1;
    if (find_task(sch, module_name)) return -1;
    SchedulerTask* t = &sch->tasks[sch->task_count++];
    memset(t, 0, sizeof(*t));
    strncpy(t->module_name, module_name, sizeof(t->module_name) - 1);
    t->priority = priority;
    t->interval_ticks = interval_ticks > 0 ? interval_ticks : 1;
    t->enabled = 1;
    t->reliability_ewma = 1.0;
    return sch->task_count - 1;
}

const char* scheduler_select(SchedulerState* sch) {
    if (!sch) return NULL;
    int best = -1;
    int best_priority = -2147483647;
    for (int i = 0; i < sch->task_count; i++) {
        SchedulerTask* t = &sch->tasks[i];
        if (!t->enabled || (sch->current_tick - t->last_tick) < t->interval_ticks) continue;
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
    SchedulerTask* task = find_task(sch, module_name);
    if (!task) return -1;
    task->enabled = enabled ? 1 : 0;
    return 0;
}

void scheduler_set_policy(SchedulerState* sch, const SchedulerPolicyConfig* config) {
    if (!sch || !config || config->deadline_horizon_ms == 0 ||
        !isfinite(config->urgency_weight) || !isfinite(config->importance_weight) ||
        !isfinite(config->novelty_weight) || !isfinite(config->aging_per_second) ||
        !isfinite(config->deadline_weight) || !isfinite(config->cost_weight) ||
        config->urgency_weight < 0 || config->importance_weight < 0 ||
        config->novelty_weight < 0 || config->aging_per_second < 0 ||
        config->deadline_weight < 0 || config->cost_weight < 0) return;
    sch->policy = *config;
}

void scheduler_set_score_policy(SchedulerState* sch, SchedulerScorePolicy policy, void* user_data) {
    if (!sch) return;
    sch->score_policy = policy ? policy : scheduler_default_score;
    sch->score_policy_data = user_data;
}

double scheduler_default_score(const SchedulerWork* work, const SchedulerTask* task,
                               uint64_t now_ms, const SchedulerPolicyConfig* config,
                               void* user_data) {
    (void)user_data;
    if (!work || !task || !config) return -HUGE_VAL;
    double age_seconds = now_ms >= work->enqueued_ms
        ? (double)(now_ms - work->enqueued_ms) / 1000.0 : 0.0;
    double score = (double)work->priority * 10.0
        + clamp01(work->urgency) * config->urgency_weight
        + clamp01(work->importance) * config->importance_weight
        + clamp01(work->novelty) * config->novelty_weight
        + age_seconds * config->aging_per_second;

    if (work->deadline_ms != 0) {
        if (work->deadline_ms <= now_ms) {
            score += config->deadline_weight * 2.0;
        } else {
            uint64_t remaining = work->deadline_ms - now_ms;
            if (remaining < config->deadline_horizon_ms) {
                double pressure = 1.0 - (double)remaining /
                    (double)config->deadline_horizon_ms;
                score += pressure * config->deadline_weight;
            }
        }
    }

    double observed_cost = task->runtime_ewma_ms > work->estimated_cost_ms
        ? task->runtime_ewma_ms : work->estimated_cost_ms;
    score -= config->cost_weight * (observed_cost / (observed_cost + 1000.0));
    return score;
}

int scheduler_submit_work(SchedulerState* sch, const SchedulerWork* work) {
    if (!sch || !work || work->id == 0 || !work->module_name[0] ||
        memchr(work->module_name, '\\0', sizeof(work->module_name)) == NULL ||
        !isfinite(work->estimated_cost_ms) || work->estimated_cost_ms < 0.0)
        return -1;
    SchedulerTask* task = find_task(sch, work->module_name);
    if (!task || !task->enabled) return -1;
    for (int i = 0; i < sch->pending_count; ++i) {
        if (sch->pending[i].id == work->id) return -1;
    }
    if (sch->pending_count >= SCHEDULER_MAX_PENDING) {
        sch->rejected++;
        return -1;
    }
    SchedulerWork* slot = &sch->pending[sch->pending_count++];
    *slot = *work;
    slot->urgency = clamp01(work->urgency);
    slot->importance = clamp01(work->importance);
    slot->novelty = clamp01(work->novelty);
    sch->submitted++;
    return 0;
}

int scheduler_next_work(SchedulerState* sch, uint64_t now_ms, SchedulerWork* selected) {
    if (!sch || !selected || sch->pending_count == 0) return 0;
    int best = -1;
    double best_score = -HUGE_VAL;
    for (int i = 0; i < sch->pending_count; ++i) {
        SchedulerWork* work = &sch->pending[i];
        SchedulerTask* task = find_task(sch, work->module_name);
        if (!task || !task->enabled) continue;
        SchedulerScorePolicy score_fn = sch->score_policy
            ? sch->score_policy : scheduler_default_score;
        double score = score_fn(work, task, now_ms, &sch->policy, sch->score_policy_data);
        if (!isfinite(score)) continue;
        if (best < 0 || score > best_score ||
            (score == best_score && work->enqueued_ms < sch->pending[best].enqueued_ms)) {
            best = i;
            best_score = score;
        }
    }
    if (best < 0) return 0;
    *selected = sch->pending[best];
    for (int i = best; i + 1 < sch->pending_count; ++i)
        sch->pending[i] = sch->pending[i + 1];
    sch->pending_count--;
    sch->last_selected_id = selected->id;
    sch->selected++;
    strncpy(sch->selected_module, selected->module_name, sizeof(sch->selected_module) - 1);
    sch->selected_module[sizeof(sch->selected_module) - 1] = '\0';
    return 1;
}

int scheduler_cancel_work(SchedulerState* sch, uint64_t work_id) {
    if (!sch || work_id == 0) return -1;
    for (int i = 0; i < sch->pending_count; ++i) {
        if (sch->pending[i].id == work_id) {
            for (int j = i; j + 1 < sch->pending_count; ++j)
                sch->pending[j] = sch->pending[j + 1];
            sch->pending_count--;
            sch->cancelled++;
            return 0;
        }
    }
    return -1;
}

void scheduler_report_outcome(SchedulerState* sch, const char* module_name,
                              int succeeded, double runtime_ms) {
    SchedulerTask* task = find_task(sch, module_name);
    if (!task || !isfinite(runtime_ms) || runtime_ms < 0.0) return;
    const double alpha = 0.2;
    task->reliability_ewma = (1.0 - alpha) * task->reliability_ewma
        + alpha * (succeeded ? 1.0 : 0.0);
    task->runtime_ewma_ms = task->completed + task->failed == 0
        ? runtime_ms : (1.0 - alpha) * task->runtime_ewma_ms + alpha * runtime_ms;
    if (succeeded) task->completed++;
    else task->failed++;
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
