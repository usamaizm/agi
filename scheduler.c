#include "scheduler.h"
#include <math.h>
#include <string.h>

static SchedulerState state = {0};

static double clamp01(double value) {
    if (!isfinite(value) || value < 0.0) return 0.0;
    return value > 1.0 ? 1.0 : value;
}

static SchedulerCapability* find_capability(SchedulerState* s, const char* name) {
    if (!s || !name) return NULL;
    for (int i = 0; i < s->capability_count; ++i)
        if (strcmp(s->capabilities[i].name, name) == 0) return &s->capabilities[i];
    return NULL;
}

void scheduler_init(void* state_ptr) {
    SchedulerState* s = (SchedulerState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->policy.urgency_weight = 30.0;
    s->policy.importance_weight = 20.0;
    s->policy.novelty_weight = 8.0;
    s->policy.aging_per_second = 2.0;
    s->policy.deadline_weight = 35.0;
    s->policy.cost_weight = 10.0;
    s->policy.deadline_horizon_ms = 30000;
    s->score_policy = scheduler_default_score;
}

/* The scheduler is a service, not a periodically-running module. */
void scheduler_run(void* state_ptr) { (void)state_ptr; }
void scheduler_cleanup(void* state_ptr) { scheduler_init(state_ptr); }

int scheduler_register_capability(SchedulerState* s, const char* name, int base_priority) {
    if (!s || !name || !name[0] ||
        strlen(name) >= SCHEDULER_NAME_MAX ||
        s->capability_count >= SCHEDULER_MAX_CAPABILITIES ||
        find_capability(s, name)) return -1;
    SchedulerCapability* c = &s->capabilities[s->capability_count++];
    memset(c, 0, sizeof(*c));
    memcpy(c->name, name, strlen(name) + 1);
    c->base_priority = base_priority;
    c->enabled = 1;
    c->reliability_ewma = 1.0;
    return 0;
}

int scheduler_unregister_capability(SchedulerState* s, const char* name) {
    SchedulerCapability* c = find_capability(s, name);
    if (!c) return -1;
    int index = (int)(c - s->capabilities);
    for (int i = 0; i < s->pending_count;) {
        if (strcmp(s->pending[i].capability, name) == 0) {
            for (int j = i; j + 1 < s->pending_count; ++j) s->pending[j] = s->pending[j + 1];
            --s->pending_count;
            ++s->cancelled;
        } else ++i;
    }
    for (int i = index; i + 1 < s->capability_count; ++i)
        s->capabilities[i] = s->capabilities[i + 1];
    --s->capability_count;
    return 0;
}

int scheduler_set_capability_enabled(SchedulerState* s, const char* name, int enabled) {
    SchedulerCapability* c = find_capability(s, name);
    if (!c) return -1;
    c->enabled = enabled ? 1 : 0;
    return 0;
}

void scheduler_set_policy(SchedulerState* s, const SchedulerPolicyConfig* config) {
    if (!s || !config || config->deadline_horizon_ms == 0 ||
        !isfinite(config->urgency_weight) || !isfinite(config->importance_weight) ||
        !isfinite(config->novelty_weight) || !isfinite(config->aging_per_second) ||
        !isfinite(config->deadline_weight) || !isfinite(config->cost_weight) ||
        config->urgency_weight < 0 || config->importance_weight < 0 ||
        config->novelty_weight < 0 || config->aging_per_second < 0 ||
        config->deadline_weight < 0 || config->cost_weight < 0) return;
    s->policy = *config;
}

void scheduler_set_score_policy(SchedulerState* s, SchedulerScorePolicy policy, void* user_data) {
    if (!s) return;
    s->score_policy = policy ? policy : scheduler_default_score;
    s->score_policy_data = user_data;
}

double scheduler_default_score(const SchedulerWork* w, const SchedulerCapability* c,
                               uint64_t now_ms, const SchedulerPolicyConfig* p,
                               void* user_data) {
    (void)user_data;
    if (!w || !c || !p) return -HUGE_VAL;
    double age = now_ms >= w->enqueued_ms ? (double)(now_ms - w->enqueued_ms) / 1000.0 : 0.0;
    double score = ((double)c->base_priority + (double)w->priority) * 10.0
        + clamp01(w->urgency) * p->urgency_weight
        + clamp01(w->importance) * p->importance_weight
        + clamp01(w->novelty) * p->novelty_weight
        + age * p->aging_per_second;
    if (w->deadline_ms) {
        if (w->deadline_ms <= now_ms) score += p->deadline_weight * 2.0;
        else if (w->deadline_ms - now_ms < p->deadline_horizon_ms)
            score += (1.0 - (double)(w->deadline_ms - now_ms) /
                      (double)p->deadline_horizon_ms) * p->deadline_weight;
    }
    double cost = c->runtime_ewma_ms > w->estimated_cost_ms
        ? c->runtime_ewma_ms : w->estimated_cost_ms;
    score -= p->cost_weight * (cost / (cost + 1000.0));
    return score;
}

int scheduler_submit_work(SchedulerState* s, const SchedulerWork* w) {
    if (!s || !w || !w->id || !w->capability[0] ||
        !memchr(w->capability, '\0', sizeof(w->capability)) ||
        !isfinite(w->estimated_cost_ms) || w->estimated_cost_ms < 0.0) return -1;
    SchedulerCapability* c = find_capability(s, w->capability);
    if (!c || !c->enabled) return -1;
    for (int i = 0; i < s->pending_count; ++i)
        if (s->pending[i].id == w->id) return -1;
    if (s->pending_count >= SCHEDULER_MAX_PENDING) { ++s->rejected; return -1; }
    SchedulerWork* slot = &s->pending[s->pending_count++];
    *slot = *w;
    slot->urgency = clamp01(w->urgency);
    slot->importance = clamp01(w->importance);
    slot->novelty = clamp01(w->novelty);
    ++s->submitted;
    return 0;
}

int scheduler_next_work(SchedulerState* s, uint64_t now_ms, SchedulerWork* selected) {
    if (!s || !selected || !s->pending_count) return 0;
    int best = -1;
    double best_score = -HUGE_VAL;
    SchedulerScorePolicy score_fn = s->score_policy ? s->score_policy : scheduler_default_score;
    for (int i = 0; i < s->pending_count; ++i) {
        SchedulerWork* w = &s->pending[i];
        SchedulerCapability* c = find_capability(s, w->capability);
        if (!c || !c->enabled) continue;
        double score = score_fn(w, c, now_ms, &s->policy, s->score_policy_data);
        if (!isfinite(score)) continue;
        if (best < 0 || score > best_score ||
            (score == best_score && w->enqueued_ms < s->pending[best].enqueued_ms)) {
            best = i;
            best_score = score;
        }
    }
    if (best < 0) return 0;
    *selected = s->pending[best];
    for (int i = best; i + 1 < s->pending_count; ++i) s->pending[i] = s->pending[i + 1];
    --s->pending_count;
    s->last_selected_id = selected->id;
    ++s->selected;
    return 1;
}

int scheduler_cancel_work(SchedulerState* s, uint64_t id) {
    if (!s || !id) return -1;
    for (int i = 0; i < s->pending_count; ++i) {
        if (s->pending[i].id != id) continue;
        for (int j = i; j + 1 < s->pending_count; ++j) s->pending[j] = s->pending[j + 1];
        --s->pending_count;
        ++s->cancelled;
        return 0;
    }
    return -1;
}

void scheduler_report_outcome(SchedulerState* s, const char* name, int succeeded, double runtime_ms) {
    SchedulerCapability* c = find_capability(s, name);
    if (!c || !isfinite(runtime_ms) || runtime_ms < 0.0) return;
    const double alpha = 0.2;
    c->reliability_ewma = (1.0 - alpha) * c->reliability_ewma + alpha * (succeeded ? 1.0 : 0.0);
    c->runtime_ewma_ms = c->completed + c->failed == 0
        ? runtime_ms : (1.0 - alpha) * c->runtime_ewma_ms + alpha * runtime_ms;
    if (succeeded) ++c->completed; else ++c->failed;
}

int scheduler_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST && msg->size == sizeof(SchedulerCmdMsg)) {
        SchedulerCmdMsg p; memcpy(&p, msg->data, sizeof(p));
        if (p.magic != SCHEDULER_CMD_MAGIC) return -1;
    if (p.op==SCHEDULER_CMD_REGISTER) {
        if (!memchr(p.name,0,sizeof p.name)) return -1;
        return scheduler_register_capability(&state,p.name,p.priority);
    }
    if (p.op==SCHEDULER_CMD_SUBMIT) {
        if (!memchr(p.name,0,sizeof p.name)||!p.work_id||!isfinite(p.urgency)||!isfinite(p.importance)||!isfinite(p.novelty)||!isfinite(p.estimated_cost_ms)||p.estimated_cost_ms<0) return -1;
        SchedulerWork w; memset(&w,0,sizeof w); w.id=p.work_id; memcpy(w.capability,p.name,sizeof w.capability); w.priority=p.priority; w.urgency=p.urgency; w.importance=p.importance; w.novelty=p.novelty; w.estimated_cost_ms=p.estimated_cost_ms; w.enqueued_ms=p.now_ms;
        return scheduler_submit_work(&state,&w);
    }
    if (p.op==SCHEDULER_CMD_NEXT) { SchedulerWork sel; return scheduler_next_work(&state,p.now_ms,&sel)==1?0:-1; }
    if (p.op==SCHEDULER_CMD_CANCEL) return scheduler_cancel_work(&state,p.work_id);
    return -1;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SchedulerReportMsg)) {
        return -1;
    }
    SchedulerReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (state.capability_count < 0 ||
        state.capability_count > SCHEDULER_MAX_CAPABILITIES ||
        state.pending_count < 0 ||
        state.pending_count > SCHEDULER_MAX_PENDING) {
        return -1;
    }
    int64_t enabled = 0;
    for (int i = 0; i < state.capability_count; i++) {
        if (state.capabilities[i].enabled) enabled++;
    }
    if (payload.capability_count != (int64_t)state.capability_count ||
        payload.enabled_capability_count != enabled ||
        payload.pending_count != (int64_t)state.pending_count ||
        payload.last_selected_id != state.last_selected_id ||
        payload.submitted != state.submitted ||
        payload.selected != state.selected ||
        payload.cancelled != state.cancelled ||
        payload.rejected != state.rejected) {
        return -1;
    }
    return 0;
}

SchedulerState* scheduler_module_state(void) { return &state; }

Module* scheduler_module(void) {
    static Module m = {0};
    if (!m.name[0]) module_create(&m, "scheduler", &state, scheduler_init, scheduler_run, scheduler_cleanup);
    return &m;
}
