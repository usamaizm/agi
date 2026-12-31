#include "experiment_runner.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "knowledge_graph.h"
#include "memory_safety.h"

static ExperimentRunnerState state = {0};

void experiment_runner_init(void* state_ptr) {
    ExperimentRunnerState* s = (ExperimentRunnerState*)state_ptr;
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->next_id = 1;
}

void experiment_runner_run(void* state_ptr) {
    (void)state_ptr; /* trials arrive as scored outcomes from a
                        caller; the runner never fabricates one */
}

void experiment_runner_cleanup(void* state_ptr) {
    experiment_runner_init(state_ptr);
}

static int field_ok(const char* field, size_t size) {
    return field && field[0] != '\0' && strlen(field) < size;
}

static int state_ok(const ExperimentRunnerState* s) {
    return s && s->run_count >= 0 &&
           s->run_count <= EXPERIMENT_RUNNER_MAX_RUNS &&
           s->next_id >= 1;
}

static ExperimentRun* find_run(ExperimentRunnerState* s, int id) {
    if (!s || id <= 0) return NULL;
    for (int i = 0; i < s->run_count; i++) {
        if (s->runs[i].id == id) return &s->runs[i];
    }
    return NULL;
}

const ExperimentRun* experiment_runner_get(
    const ExperimentRunnerState* s, int id) {
    if (!s || id <= 0) return NULL;
    for (int i = 0; i < s->run_count; i++) {
        if (s->runs[i].id == id) return &s->runs[i];
    }
    return NULL;
}

int experiment_runner_propose(ExperimentRunnerState* s,
                              const char* name,
                              const char* subject,
                              const char* predicate,
                              const char* object,
                              const char* method,
                              int min_trials, int max_trials,
                              float success_threshold) {
    if (!state_ok(s) ||
        !field_ok(name, EXPERIMENT_RUNNER_NAME_MAX) ||
        !field_ok(subject, ACTIVE_LEARNING_SUBJECT_MAX) ||
        !field_ok(predicate, ACTIVE_LEARNING_PREDICATE_MAX) ||
        strlen(predicate) + 4 >= ACTIVE_LEARNING_PREDICATE_MAX ||
        !field_ok(object, ACTIVE_LEARNING_OBJECT_MAX) ||
        !field_ok(method, EXPERIMENT_RUNNER_METHOD_MAX) ||
        min_trials < 1 || max_trials < min_trials ||
        max_trials > EXPERIMENT_RUNNER_MAX_TRIALS ||
        !isfinite(success_threshold) ||
        success_threshold <= 0.0f || success_threshold >= 1.0f ||
        s->run_count >= EXPERIMENT_RUNNER_MAX_RUNS ||
        s->next_id == INT_MAX) {
        return -1;
    }
    for (int i = 0; i < s->run_count; i++) {
        const ExperimentRun* r = &s->runs[i];
        if ((r->status == EXPERIMENT_RUNNER_PROPOSED ||
             r->status == EXPERIMENT_RUNNER_RUNNING) &&
            strcmp(r->name, name) == 0) {
            return -1; /* one live run per name */
        }
    }
    ExperimentRun* r = &s->runs[s->run_count++];
    memset(r, 0, sizeof(*r));
    r->id = s->next_id++;
    safe_strcpy(r->name, name, sizeof(r->name));
    safe_strcpy(r->subject, subject, sizeof(r->subject));
    safe_strcpy(r->predicate, predicate, sizeof(r->predicate));
    safe_strcpy(r->object, object, sizeof(r->object));
    safe_strcpy(r->method, method, sizeof(r->method));
    r->status = EXPERIMENT_RUNNER_PROPOSED;
    r->verdict = EXPERIMENT_RUNNER_VERDICT_NONE;
    r->min_trials = min_trials;
    r->max_trials = max_trials;
    r->success_threshold = success_threshold;
    return r->id;
}

int experiment_runner_propose_from_candidate(ExperimentRunnerState* s,
                                             ActiveLearningState* al,
                                             int candidate_id,
                                             const char* name,
                                             const char* method,
                                             int min_trials,
                                             int max_trials,
                                             float success_threshold) {
    const ActiveLearningCandidate* c =
        active_learning_get(al, candidate_id);
    if (!c || c->status != ACTIVE_LEARNING_OPEN) return -1;
    int id = experiment_runner_propose(s, name, c->subject,
                                       c->predicate, c->object,
                                       method, min_trials, max_trials,
                                       success_threshold);
    if (id < 0) return -1;
    if (active_learning_mark_selected(al, candidate_id) != 0) {
        /* Cannot happen after the OPEN check above in-process,
         * but never leave a run pointing at an unselected
         * candidate: abort the just-proposed run. */
        (void)experiment_runner_abort(s, id);
        return -1;
    }
    ExperimentRun* r = find_run(s, id);
    if (r) r->candidate_id = candidate_id;
    return id;
}

int experiment_runner_attach_ledger(ExperimentRunnerState* s, int id,
                                    ExperimentsState* ledger,
                                    float baseline_score) {
    if (!state_ok(s) || !ledger || !isfinite(baseline_score)) return -1;
    ExperimentRun* r = find_run(s, id);
    if (!r || r->status != EXPERIMENT_RUNNER_PROPOSED ||
        r->ledger_experiment_id != 0) {
        return -1;
    }
    int ledger_id = experiments_create(ledger, r->name,
                                       "experiment_runner",
                                       baseline_score);
    if (ledger_id < 0) return -1;
    r->ledger_experiment_id = ledger_id;
    return 0;
}

int experiment_runner_start(ExperimentRunnerState* s, int id) {
    if (!state_ok(s)) return -1;
    ExperimentRun* r = find_run(s, id);
    if (!r || r->status != EXPERIMENT_RUNNER_PROPOSED) return -1;
    r->status = EXPERIMENT_RUNNER_RUNNING;
    return 0;
}

int experiment_runner_record_trial(ExperimentRunnerState* s, int id,
                                   int success) {
    if (!state_ok(s) || (success != 0 && success != 1)) return -1;
    ExperimentRun* r = find_run(s, id);
    if (!r || r->status != EXPERIMENT_RUNNER_RUNNING ||
        r->trials >= r->max_trials) {
        return -1;
    }
    r->trials++;
    if (success) r->successes++;
    return 0;
}

int experiment_runner_wilson_interval(int successes, int trials,
                                      float* low_out, float* high_out) {
    if (!low_out || !high_out || trials <= 0 ||
        successes < 0 || successes > trials) {
        return -1;
    }
    const double z = 1.96;
    double n = (double)trials;
    double p = (double)successes / n;
    double denom = 1.0 + z * z / n;
    double centre = (p + z * z / (2.0 * n)) / denom;
    double margin = z * sqrt(p * (1.0 - p) / n +
                             z * z / (4.0 * n * n)) / denom;
    double low = centre - margin;
    double high = centre + margin;
    if (low < 0.0) low = 0.0;
    if (high > 1.0) high = 1.0;
    *low_out = (float)low;
    *high_out = (float)high;
    return 0;
}

int experiment_runner_conclude(ExperimentRunnerState* s, int id,
                               ExperimentsState* ledger,
                               ActiveLearningState* al) {
    if (!state_ok(s)) return -1;
    ExperimentRun* r = find_run(s, id);
    if (!r || r->status != EXPERIMENT_RUNNER_RUNNING) return -1;

    float low = 0.0f;
    float high = 1.0f;
    float posterior = 0.5f;
    ExperimentRunnerVerdict verdict = EXPERIMENT_RUNNER_INCONCLUSIVE;
    if (r->trials >= r->min_trials &&
        experiment_runner_wilson_interval(r->successes, r->trials,
                                          &low, &high) == 0) {
        posterior = (float)(r->successes + 1) / (float)(r->trials + 2);
        if (low >= r->success_threshold) {
            verdict = EXPERIMENT_RUNNER_SUPPORTED;
        } else if (high < r->success_threshold) {
            verdict = EXPERIMENT_RUNNER_REFUTED;
        }
    } else if (r->trials > 0) {
        (void)experiment_runner_wilson_interval(r->successes,
                                                r->trials,
                                                &low, &high);
        posterior = (float)(r->successes + 1) / (float)(r->trials + 2);
    }
    /* Too few trials is inconclusive by registration, however
     * lopsided the early results look: no optional stopping. */

    uint64_t assertion_id = 0;
    if (verdict == EXPERIMENT_RUNNER_SUPPORTED ||
        verdict == EXPERIMENT_RUNNER_REFUTED) {
        Assertion a;
        memset(&a, 0, sizeof(a));
        safe_strcpy(a.subject, r->subject, sizeof(a.subject));
        if (verdict == EXPERIMENT_RUNNER_SUPPORTED) {
            safe_strcpy(a.predicate, r->predicate, sizeof(a.predicate));
            a.confidence = posterior;
        } else {
            /* Polarity twin, per the knowledge-graph dispute
             * convention; proposal bounded the predicate so
             * "NOT " always fits. */
            snprintf(a.predicate, sizeof(a.predicate),
                     "NOT %.27s", r->predicate);
            a.confidence = 1.0f - posterior;
        }
        safe_strcpy(a.object, r->object, sizeof(a.object));
        a.category = ASSERT_EMPIRICAL;
        a.source_type = SRC_LEARNING;
        snprintf(a.source_id, sizeof(a.source_id),
                 "experiment_runner:%d", r->id);
        safe_strcpy(a.method, r->method, sizeof(a.method));
        a.episode_id = -1;
        a.status = ASSERT_PROPOSED; /* evidence proposes, never accepts */
        a.supersedes_id = -1;
        a.retracts_id = -1;
        int64_t written = kg_assert_add(&a);
        if (written <= 0) return -1; /* still RUNNING, retryable */
        assertion_id = (uint64_t)written;
        /* Belt and braces: whatever the store did, the result of
         * an experiment is never left ACCEPTED by this module. */
        Assertion stored;
        if (kg_assert_get(assertion_id, &stored) != 0 ||
            stored.status == ASSERT_ACCEPTED) {
            return -1;
        }
    }

    r->status = EXPERIMENT_RUNNER_CONCLUDED;
    r->verdict = verdict;
    r->posterior = posterior;
    r->wilson_low = low;
    r->wilson_high = high;
    r->assertion_id = assertion_id;
    s->concluded++;
    if (verdict == EXPERIMENT_RUNNER_INCONCLUSIVE) {
        s->abstentions++;
    } else {
        s->assertions_proposed++;
    }

    if (ledger && r->ledger_experiment_id > 0 && r->trials > 0) {
        float rate = (float)r->successes / (float)r->trials;
        (void)experiments_complete(ledger, r->ledger_experiment_id,
                                   rate);
    }
    if (al && r->candidate_id > 0 &&
        verdict != EXPERIMENT_RUNNER_INCONCLUSIVE) {
        /* Reliability from interval width: a narrow interval is a
         * trustworthy channel. Clamped into (0.5,1] as the Bayes
         * update requires. */
        float reliability = 1.0f - (high - low) * 0.5f;
        if (reliability <= 0.5f) reliability = 0.51f;
        if (reliability > 0.99f) reliability = 0.99f;
        (void)active_learning_record_outcome(
            al, r->candidate_id,
            verdict == EXPERIMENT_RUNNER_SUPPORTED ? 1 : 0,
            reliability);
    }
    return 0;
}

int experiment_runner_abort(ExperimentRunnerState* s, int id) {
    if (!state_ok(s)) return -1;
    ExperimentRun* r = find_run(s, id);
    if (!r || (r->status != EXPERIMENT_RUNNER_PROPOSED &&
               r->status != EXPERIMENT_RUNNER_RUNNING)) {
        return -1;
    }
    r->status = EXPERIMENT_RUNNER_ABORTED;
    return 0;
}

int experiment_runner_handle_message(const Message* msg) {
    if (!msg || msg->type != MSG_REQUEST || msg->is_remote ||
        msg->size != sizeof(ExperimentRunnerCommandMsg)) {
        return -1;
    }
    ExperimentRunnerCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (cmd.magic != EXPERIMENT_RUNNER_COMMAND_MAGIC) return -1;
    switch (cmd.op) {
        case EXPERIMENT_RUNNER_OP_START:
            return experiment_runner_start(&state, cmd.run_id);
        case EXPERIMENT_RUNNER_OP_TRIAL:
            return experiment_runner_record_trial(&state, cmd.run_id,
                                                  cmd.success);
        case EXPERIMENT_RUNNER_OP_CONCLUDE:
            return experiment_runner_conclude(&state, cmd.run_id,
                                              NULL, NULL);
        case EXPERIMENT_RUNNER_OP_ABORT:
            return experiment_runner_abort(&state, cmd.run_id);
        default:
            return -1;
    }
}

ExperimentRunnerState* experiment_runner_module_state(void) {
    return &state;
}

Module* experiment_runner_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "experiment_runner", &state,
                      experiment_runner_init, experiment_runner_run,
                      experiment_runner_cleanup);
    }
    return &m;
}
