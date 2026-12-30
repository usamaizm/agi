#include "evaluator.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include "memory_safety.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static EvaluatorState state = {0};

/* Text NUL-terminated within the field, zero-padded past
 * the NUL, and nonempty. */
static int evaluator_field(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int evaluator_counts_valid(const EvaluatorState* ev) {
    return ev->metric_count >= 0 &&
           ev->metric_count <= EVALUATOR_MAX_METRICS &&
           ev->evaluation_count >= 0;
}

static int evaluator_metric_valid(float value, float weight) {
    return isfinite(value) && isfinite(weight) && weight >= 0.0f;
}

void evaluator_init(void* state_) {
    EvaluatorState* ev = (EvaluatorState*)state_;
    if (!ev) return;
    memset(ev, 0, sizeof(*ev));
    ev->last_score = -1.0f; /* unreported */
}

void evaluator_run(void* state_) {
    /* Ticking scores nothing and counts no evaluation. */
    (void)state_;
}

void evaluator_cleanup(void* state_) {
    evaluator_init(state_);
}

int evaluator_set_metric(EvaluatorState* ev, const char* name,
                         float value, float weight) {
    if (!ev || !name || name[0] == '\0' ||
        strlen(name) >= sizeof(ev->metrics[0].name) ||
        !evaluator_metric_valid(value, weight) ||
        !evaluator_counts_valid(ev) ||
        ev->metric_count >= EVALUATOR_MAX_METRICS) {
        return -1;
    }
    for (int i = 0; i < ev->metric_count; i++) {
        if (strcmp(ev->metrics[i].name, name) == 0) return -1;
    }
    EvaluatorMetric* m = &ev->metrics[ev->metric_count];
    memset(m, 0, sizeof(*m));
    safe_strcpy(m->name, name, sizeof(m->name));
    m->value = value;
    m->weight = weight;
    ev->metric_count++;
    return ev->metric_count - 1;
}

float evaluator_score(EvaluatorState* ev) {
    if (!ev || !evaluator_counts_valid(ev) || ev->metric_count == 0 ||
        ev->evaluation_count >= INT_MAX) {
        return -1.0f; /* unreported */
    }
    float total = 0.0f;
    float weight_total = 0.0f;
    for (int i = 0; i < ev->metric_count; i++) {
        total += ev->metrics[i].value * ev->metrics[i].weight;
        weight_total += ev->metrics[i].weight;
    }
    if (!(weight_total > 0.0f) || !isfinite(total)) {
        return -1.0f; /* unreported */
    }
    ev->last_score = total / weight_total;
    ev->evaluation_count++;
    return ev->last_score;
}

float evaluator_get_metric(EvaluatorState* ev, const char* name) {
    if (!ev || !name || !evaluator_counts_valid(ev)) return NAN;
    for (int i = 0; i < ev->metric_count; i++) {
        if (strcmp(ev->metrics[i].name, name) == 0) {
            return ev->metrics[i].value;
        }
    }
    return NAN;
}

int evaluator_handle_command(const Message* msg) {
    if (!msg || msg->type != MSG_REQUEST || msg->is_remote || msg->size != sizeof(EvaluatorCmdMsg)) return -1;
    EvaluatorCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != EVALUATOR_CMD_MAGIC) return -1;
    int result = -1; double value_f = 0; const char* text = NULL;
    if (p.op == EVALUATOR_CMD_SET) {
        if (memchr(p.name,0,sizeof p.name) && p.name[0]) {
            result = evaluator_set_metric(&state, p.name, p.value, p.weight) >= 0 ? 0 : -1;
            if (result == 0) { value_f = p.value; text = p.name; }
        }
    } else if (p.op == EVALUATOR_CMD_SCORE) {
        float score = evaluator_score(&state);
        result = score >= 0.0f ? 0 : -1;
        if (result == 0) value_f = score;  /* abstain: no fabricated score */
    }
    proto_reply_module("evaluator", msg, p.op, result, state.metric_count, value_f, text);
    return result;
}
int evaluator_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return evaluator_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(EvaluatorReportMsg)) {
        return -1;
    }
    EvaluatorReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    if (!evaluator_field(payload.name, sizeof(payload.name)) ||
        !evaluator_metric_valid(payload.value, payload.weight) ||
        !evaluator_counts_valid(&state) ||
        state.metric_count >= EVALUATOR_MAX_METRICS) {
        return -1;
    }
    for (int i = 0; i < state.metric_count; i++) {
        if (strcmp(state.metrics[i].name, payload.name) == 0) {
            return -1;
        }
    }
    EvaluatorMetric* m = &state.metrics[state.metric_count];
    memset(m, 0, sizeof(*m));
    memcpy(m->name, payload.name, sizeof(m->name));
    m->value = payload.value;
    m->weight = payload.weight;
    state.metric_count++;
    return 0;
}

EvaluatorState* evaluator_module_state(void) {
    return &state;
}

Module* evaluator_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "evaluator", &state, evaluator_init,
                      evaluator_run, evaluator_cleanup);
    }
    return &m;
}
