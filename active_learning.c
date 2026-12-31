#include "active_learning.h"

#include <limits.h>
#include <math.h>
#include <string.h>

#include "curiosity.h"
#include "knowledge_graph.h"
#include "memory_safety.h"

static ActiveLearningState state = {0};

void active_learning_init(void* state_ptr) {
    ActiveLearningState* s = (ActiveLearningState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->next_id = 1;
}

void active_learning_run(void* state_ptr) {
    (void)state_ptr; /* event-driven: ranking happens on request,
                        never on a tick, and nothing is selected
                        or learned without a scored outcome */
}

void active_learning_cleanup(void* state_ptr) {
    active_learning_init(state_ptr);
}

static int field_ok(const char* field, size_t size) {
    return field && field[0] != '\0' && strlen(field) < size;
}

static int candidate_fields_ok(const char* subject,
                               const char* predicate,
                               const char* object,
                               float belief, float value, float cost) {
    return field_ok(subject, ACTIVE_LEARNING_SUBJECT_MAX) &&
           field_ok(predicate, ACTIVE_LEARNING_PREDICATE_MAX) &&
           field_ok(object, ACTIVE_LEARNING_OBJECT_MAX) &&
           isfinite(belief) && belief > 0.0f && belief < 1.0f &&
           isfinite(value) && value > 0.0f && value <= 10.0f &&
           isfinite(cost) && cost >= 0.0f && cost <= 1000.0f;
}

static int state_ok(const ActiveLearningState* s) {
    return s && s->candidate_count >= 0 &&
           s->candidate_count <= ACTIVE_LEARNING_MAX_CANDIDATES &&
           s->next_id >= 1;
}

float active_learning_entropy(float belief) {
    if (!isfinite(belief) || belief < 0.0f || belief > 1.0f) return -1.0f;
    if (belief == 0.0f || belief == 1.0f) return 0.0f;
    double p = (double)belief;
    double h = -(p * log2(p) + (1.0 - p) * log2(1.0 - p));
    return (float)h;
}

float active_learning_acquisition_score(const ActiveLearningCandidate* c) {
    if (!c || !candidate_fields_ok(c->subject, c->predicate, c->object,
                                   c->belief, c->value, c->cost)) {
        return -1.0f;
    }
    float gain = active_learning_entropy(c->belief);
    if (gain < 0.0f) return -1.0f;
    return c->value * gain / (1.0f + c->cost);
}

static ActiveLearningCandidate* find_candidate(ActiveLearningState* s,
                                               int id) {
    if (!s || id <= 0) return NULL;
    for (int i = 0; i < s->candidate_count; i++) {
        if (s->candidates[i].id == id) return &s->candidates[i];
    }
    return NULL;
}

const ActiveLearningCandidate* active_learning_get(
    const ActiveLearningState* s, int id) {
    if (!s || id <= 0) return NULL;
    for (int i = 0; i < s->candidate_count; i++) {
        if (s->candidates[i].id == id) return &s->candidates[i];
    }
    return NULL;
}

static int triple_live(const ActiveLearningState* s, const char* subject,
                       const char* predicate, const char* object) {
    for (int i = 0; i < s->candidate_count; i++) {
        const ActiveLearningCandidate* c = &s->candidates[i];
        if (c->status != ACTIVE_LEARNING_RESOLVED &&
            strcmp(c->subject, subject) == 0 &&
            strcmp(c->predicate, predicate) == 0 &&
            strcmp(c->object, object) == 0) {
            return 1;
        }
    }
    return 0;
}

int active_learning_add_candidate(ActiveLearningState* s,
                                  const char* subject,
                                  const char* predicate,
                                  const char* object,
                                  float belief, float value, float cost) {
    if (!state_ok(s) ||
        !candidate_fields_ok(subject, predicate, object,
                             belief, value, cost) ||
        s->candidate_count >= ACTIVE_LEARNING_MAX_CANDIDATES ||
        s->next_id == INT_MAX ||
        triple_live(s, subject, predicate, object)) {
        return -1;
    }
    ActiveLearningCandidate* c = &s->candidates[s->candidate_count++];
    memset(c, 0, sizeof(*c));
    c->id = s->next_id++;
    safe_strcpy(c->subject, subject, sizeof(c->subject));
    safe_strcpy(c->predicate, predicate, sizeof(c->predicate));
    safe_strcpy(c->object, object, sizeof(c->object));
    c->belief = belief;
    c->value = value;
    c->cost = cost;
    c->status = ACTIVE_LEARNING_OPEN;
    return c->id;
}

int active_learning_seed_from_knowledge_graph(ActiveLearningState* s,
                                              int max_add,
                                              float value, float cost) {
    if (!state_ok(s) || max_add <= 0 ||
        !isfinite(value) || value <= 0.0f || value > 10.0f ||
        !isfinite(cost) || cost < 0.0f || cost > 1000.0f) {
        return -1;
    }
    /* Unaccepted claims are the testable ones. ACCEPTED assertions
     * are never seeded (nothing to learn) and RETRACTED ones are
     * settled history. */
    const int statuses[2] = {ASSERT_PROPOSED, ASSERT_DISPUTED};
    int added = 0;
    for (int k = 0; k < 2 && added < max_add; k++) {
        Assertion found[ACTIVE_LEARNING_MAX_CANDIDATES];
        int n = kg_assert_query_all(NULL, NULL, NULL, statuses[k],
                                    found,
                                    ACTIVE_LEARNING_MAX_CANDIDATES);
        if (n < 0) return added > 0 ? added : -1;
        for (int i = 0; i < n && added < max_add; i++) {
            const Assertion* a = &found[i];
            int already = 0;
            for (int j = 0; j < s->candidate_count; j++) {
                if (s->candidates[j].assertion_id == a->id &&
                    a->id != 0) {
                    already = 1;
                    break;
                }
            }
            if (already) continue;
            float belief = a->confidence;
            if (!isfinite(belief)) continue;
            if (belief < 0.01f) belief = 0.01f;
            if (belief > 0.99f) belief = 0.99f;
            int id = active_learning_add_candidate(
                s, a->subject, a->predicate, a->object,
                belief, value, cost);
            if (id < 0) continue; /* duplicate triple or full table */
            ActiveLearningCandidate* c = find_candidate(s, id);
            if (c) c->assertion_id = a->id;
            added++;
        }
    }
    return added;
}

int active_learning_rank(const ActiveLearningState* s,
                         int* ids_out, int max_out) {
    if (!state_ok(s) || !ids_out || max_out <= 0) return -1;
    int order[ACTIVE_LEARNING_MAX_CANDIDATES];
    float scores[ACTIVE_LEARNING_MAX_CANDIDATES];
    int n = 0;
    for (int i = 0; i < s->candidate_count; i++) {
        const ActiveLearningCandidate* c = &s->candidates[i];
        if (c->status != ACTIVE_LEARNING_OPEN) continue;
        float score = active_learning_acquisition_score(c);
        if (score < 0.0f) continue;
        order[n] = i;
        scores[n] = score;
        n++;
    }
    /* Insertion sort: score desc, cost asc, id asc. The table is
     * bounded at 64, so O(n^2) is exact and allocation-free. */
    for (int i = 1; i < n; i++) {
        int idx = order[i];
        float score = scores[i];
        int j = i - 1;
        while (j >= 0) {
            const ActiveLearningCandidate* a = &s->candidates[order[j]];
            const ActiveLearningCandidate* b = &s->candidates[idx];
            int a_first = scores[j] > score ||
                          (scores[j] == score &&
                           (a->cost < b->cost ||
                            (a->cost == b->cost && a->id < b->id)));
            if (a_first) break;
            order[j + 1] = order[j];
            scores[j + 1] = scores[j];
            j--;
        }
        order[j + 1] = idx;
        scores[j + 1] = score;
    }
    int written = n < max_out ? n : max_out;
    for (int i = 0; i < written; i++) {
        ids_out[i] = s->candidates[order[i]].id;
    }
    return written;
}

int active_learning_select_next(ActiveLearningState* s,
                                float min_score, float budget_cost) {
    if (!state_ok(s) || !isfinite(min_score) || min_score < 0.0f ||
        !isfinite(budget_cost) || budget_cost < 0.0f) {
        return -1;
    }
    int ids[ACTIVE_LEARNING_MAX_CANDIDATES];
    int n = active_learning_rank(s, ids, ACTIVE_LEARNING_MAX_CANDIDATES);
    for (int i = 0; i < n; i++) {
        ActiveLearningCandidate* c = find_candidate(s, ids[i]);
        if (!c) continue;
        float score = active_learning_acquisition_score(c);
        if (score < min_score) break; /* ranked: nothing later qualifies */
        if (c->cost > budget_cost) continue; /* a cheaper one may fit */
        c->status = ACTIVE_LEARNING_SELECTED;
        s->selections++;
        s->last_selected_id = c->id;
        return c->id;
    }
    s->abstentions++;
    s->last_selected_id = 0;
    return 0;
}

int active_learning_mark_selected(ActiveLearningState* s, int id) {
    if (!state_ok(s)) return -1;
    ActiveLearningCandidate* c = find_candidate(s, id);
    if (!c || c->status != ACTIVE_LEARNING_OPEN) return -1;
    c->status = ACTIVE_LEARNING_SELECTED;
    s->selections++;
    s->last_selected_id = c->id;
    return 0;
}

int active_learning_record_outcome(ActiveLearningState* s, int id,
                                   int observed, float reliability) {
    if (!state_ok(s) || (observed != 0 && observed != 1) ||
        !isfinite(reliability) || reliability <= 0.5f ||
        reliability > 1.0f) {
        return -1;
    }
    ActiveLearningCandidate* c = find_candidate(s, id);
    if (!c || c->status == ACTIVE_LEARNING_RESOLVED ||
        !isfinite(c->belief) || c->belief <= 0.0f || c->belief >= 1.0f) {
        return -1;
    }
    double prior = (double)c->belief;
    double r = (double)reliability;
    /* P(true | report) by Bayes: a truthful channel reports the
     * observed value with probability r when it holds and 1-r
     * when it does not. */
    double likelihood_true = observed ? r : 1.0 - r;
    double likelihood_false = observed ? 1.0 - r : r;
    double numerator = prior * likelihood_true;
    double denominator = numerator + (1.0 - prior) * likelihood_false;
    if (!(denominator > 0.0) || !isfinite(denominator)) return -1;
    double posterior = numerator / denominator;
    if (posterior < 1e-9) posterior = 1e-9;
    if (posterior > 1.0 - 1e-9) posterior = 1.0 - 1e-9;
    /* Realized information gain: KL(posterior || prior), bits. */
    double gain = posterior * log2(posterior / prior) +
                  (1.0 - posterior) *
                      log2((1.0 - posterior) / (1.0 - prior));
    if (!isfinite(gain) || gain < 0.0) gain = 0.0;

    c->belief = (float)posterior;
    c->trials++;
    if (observed) c->successes++;
    c->last_realized_gain = (float)gain;
    c->status = (posterior >= (double)ACTIVE_LEARNING_RESOLVE_HIGH ||
                 posterior <= (double)ACTIVE_LEARNING_RESOLVE_LOW)
                    ? ACTIVE_LEARNING_RESOLVED
                    : ACTIVE_LEARNING_OPEN;
    s->outcomes++;
    s->total_realized_gain += gain;

    /* The scored reward for curiosity is the measured gain, not
     * the outcome's polarity: learning that a claim is false is
     * worth as much as learning it is true. Subjects too long for
     * a curiosity word simply do not bank reward. */
    if (strlen(c->subject) < CURIOSITY_WORD_MAX) {
        float reward = gain > 1.0 ? 1.0f : (float)gain;
        (void)curiosity_record_outcome(c->subject, reward);
    }
    return 0;
}

static int msg_field_ok(const char* field, size_t size) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || i == 0) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0; /* no padding smuggling */
    }
    return 1;
}

int active_learning_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_REQUEST || msg->is_remote ||
        msg->size != sizeof(ActiveLearningCommandMsg)) {
        return -1;
    }
    ActiveLearningCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != ACTIVE_LEARNING_COMMAND_MAGIC) return -1;
    switch (cmd.op) {
        case ACTIVE_LEARNING_OP_ADD:
            if (!msg_field_ok(cmd.subject, sizeof(cmd.subject)) ||
                !msg_field_ok(cmd.predicate, sizeof(cmd.predicate)) ||
                !msg_field_ok(cmd.object, sizeof(cmd.object))) {
                return -1;
            }
            return active_learning_add_candidate(
                       &state, cmd.subject, cmd.predicate, cmd.object,
                       cmd.belief, cmd.value, cmd.cost) > 0
                       ? 0
                       : -1;
        case ACTIVE_LEARNING_OP_SELECT: {
            int picked = active_learning_select_next(
                &state, cmd.min_score, cmd.budget_cost);
            return picked >= 0 ? 0 : -1; /* abstention is success */
        }
        case ACTIVE_LEARNING_OP_OUTCOME:
            return active_learning_record_outcome(
                &state, cmd.candidate_id, cmd.observed,
                cmd.reliability);
        default:
            return -1;
    }
}

ActiveLearningState* active_learning_module_state(void) {
    return &state;
}

Module* active_learning_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "active_learning", &state,
                      active_learning_init, active_learning_run,
                      active_learning_cleanup);
    }
    return &m;
}
