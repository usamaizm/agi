#include "eval_evolution.h"
#include "memory_safety.h"

#include <string.h>

static int valid_label(const char* s, int max) {
    size_t n;
    if (!s) return 0;
    n = strlen(s);
    return n > 0 && n < (size_t)max;
}

static EvalCase* find_case(EvalEvolution* eval, const char* id) {
    int i;
    if (!eval || !id) return 0;
    for (i = 0; i < eval->case_count; i++) {
        if (strcmp(eval->cases[i].id, id) == 0) return &eval->cases[i];
    }
    return 0;
}

static const EvalCase* find_case_const(const EvalEvolution* eval,
                                       const char* id) {
    int i;
    if (!eval || !id) return 0;
    for (i = 0; i < eval->case_count; i++) {
        if (strcmp(eval->cases[i].id, id) == 0) return &eval->cases[i];
    }
    return 0;
}

void eval_evolution_init(EvalEvolution* eval) {
    if (!eval) return;
    memset(eval, 0, sizeof(*eval));
}

int eval_evolution_add_case(EvalEvolution* eval, const char* id,
                            const char* family, EvalSplit split) {
    EvalCase* c;
    if (!eval || !valid_label(id, EVAL_EVOLUTION_ID_MAX) ||
        !valid_label(family, EVAL_EVOLUTION_FAMILY_MAX)) {
        return -1;
    }
    if (split != EVAL_SPLIT_TRAIN && split != EVAL_SPLIT_DEVELOPMENT &&
        split != EVAL_SPLIT_HELD_OUT) {
        return -1;
    }
    if (eval->case_count >= EVAL_EVOLUTION_MAX_CASES) return -1;
    if (find_case(eval, id)) return -1; /* ids unique forever */
    if (eval->sealed && split == EVAL_SPLIT_HELD_OUT) return -1;
    c = &eval->cases[eval->case_count++];
    memset(c, 0, sizeof(*c));
    safe_strcpy(c->id, id, sizeof(c->id));
    safe_strcpy(c->family, family, sizeof(c->family));
    c->split = split;
    eval->generation++;
    c->generation = eval->generation;
    return 0;
}

int eval_evolution_retire_case(EvalEvolution* eval, const char* id) {
    EvalCase* c;
    if (!eval || !id) return -1;
    c = find_case(eval, id);
    if (!c || c->retired) return -1;
    if (c->split == EVAL_SPLIT_HELD_OUT) return -1; /* never */
    c->retired = 1;
    eval->generation++;
    return 0;
}

int eval_evolution_case_count(const EvalEvolution* eval, EvalSplit split) {
    int i, n = 0;
    if (!eval) return -1;
    if (split != EVAL_SPLIT_TRAIN && split != EVAL_SPLIT_DEVELOPMENT &&
        split != EVAL_SPLIT_HELD_OUT) {
        return -1;
    }
    for (i = 0; i < eval->case_count; i++) {
        if (!eval->cases[i].retired && eval->cases[i].split == split) n++;
    }
    return n;
}

unsigned long long eval_evolution_heldout_digest(const EvalEvolution* eval) {
    unsigned long long h = 1469598103934665603ULL; /* FNV-1a 64 */
    int i;
    if (!eval) return 0;
    for (i = 0; i < eval->case_count; i++) {
        const EvalCase* c = &eval->cases[i];
        const char* parts[2];
        int p;
        if (c->retired || c->split != EVAL_SPLIT_HELD_OUT) continue;
        parts[0] = c->id;
        parts[1] = c->family;
        for (p = 0; p < 2; p++) {
            const unsigned char* s = (const unsigned char*)parts[p];
            while (*s) {
                h ^= (unsigned long long)*s++;
                h *= 1099511628211ULL;
            }
            h ^= 0xffULL; /* field separator */
            h *= 1099511628211ULL;
        }
    }
    return h;
}

int eval_evolution_seal(EvalEvolution* eval) {
    if (!eval || eval->sealed) return -1;
    if (eval_evolution_case_count(eval, EVAL_SPLIT_HELD_OUT) < 1) return -1;
    if (eval_evolution_case_count(eval, EVAL_SPLIT_TRAIN) < 1) return -1;
    eval->sealed_heldout_digest = eval_evolution_heldout_digest(eval);
    eval->sealed = 1;
    eval->generation++;
    return 0;
}

int eval_evolution_training_access(EvalEvolution* eval, const char* id) {
    const EvalCase* c;
    if (!eval || !id) return -1;
    c = find_case_const(eval, id);
    if (!c || c->retired) return -1;
    if (c->split == EVAL_SPLIT_HELD_OUT) {
        eval->leakage_refusals++;
        return 0;
    }
    return 1;
}

int eval_evolution_record_outcome(EvalEvolution* eval, const char* id,
                                  EvalRole role, EvalOutcome outcome) {
    EvalCase* c;
    if (!eval || !id || !eval->sealed) return -1;
    if (role != EVAL_ROLE_BASELINE && role != EVAL_ROLE_CANDIDATE) return -1;
    if (outcome != EVAL_OUTCOME_PASS && outcome != EVAL_OUTCOME_FAIL &&
        outcome != EVAL_OUTCOME_ABSTAIN &&
        outcome != EVAL_OUTCOME_INCONCLUSIVE) {
        return -1;
    }
    c = find_case(eval, id);
    if (!c || c->retired || c->split != EVAL_SPLIT_HELD_OUT) return -1;
    if (role == EVAL_ROLE_BASELINE) {
        c->baseline = outcome;
    } else {
        c->candidate = outcome;
    }
    return 0;
}

int eval_evolution_summary(const EvalEvolution* eval, EvalRole role,
                           EvalSummary* out) {
    EvalSummary s;
    int i, decided;
    if (!eval || !out || !eval->sealed) return -1;
    if (role != EVAL_ROLE_BASELINE && role != EVAL_ROLE_CANDIDATE) return -1;
    memset(&s, 0, sizeof(s));
    for (i = 0; i < eval->case_count; i++) {
        const EvalCase* c = &eval->cases[i];
        EvalOutcome o;
        if (c->retired || c->split != EVAL_SPLIT_HELD_OUT) continue;
        s.total++;
        o = (role == EVAL_ROLE_BASELINE) ? c->baseline : c->candidate;
        switch (o) {
            case EVAL_OUTCOME_PASS: s.passed++; break;
            case EVAL_OUTCOME_FAIL: s.failed++; break;
            case EVAL_OUTCOME_ABSTAIN: s.abstained++; break;
            case EVAL_OUTCOME_INCONCLUSIVE: s.inconclusive++; break;
            default: s.missing++; break;
        }
    }
    if (s.total < 1) return -1; /* empty selection is not a zero */
    s.score_milli = (s.passed * 1000) / s.total;
    decided = s.passed + s.failed;
    s.answered_accuracy_milli =
        decided > 0 ? (s.passed * 1000) / decided : -1;
    *out = s;
    return 0;
}

static int decided_outcome(EvalOutcome o) {
    return o == EVAL_OUTCOME_PASS || o == EVAL_OUTCOME_FAIL;
}

int eval_evolution_regressions(const EvalEvolution* eval,
                               const char* family,
                               EvalRegressionReport* out) {
    EvalRegressionReport r;
    EvalSummary base, cand;
    int i;
    if (!eval || !out || !eval->sealed) return -1;
    if (family && !valid_label(family, EVAL_EVOLUTION_FAMILY_MAX)) return -1;
    memset(&r, 0, sizeof(r));
    for (i = 0; i < eval->case_count; i++) {
        const EvalCase* c = &eval->cases[i];
        if (c->retired || c->split != EVAL_SPLIT_HELD_OUT) continue;
        if (family && strcmp(c->family, family) != 0) continue;
        if (c->baseline == EVAL_OUTCOME_NONE ||
            c->candidate == EVAL_OUTCOME_NONE) {
            continue;
        }
        r.compared++;
        if (c->baseline == EVAL_OUTCOME_PASS &&
            c->candidate == EVAL_OUTCOME_FAIL) {
            r.regressions++;
        }
        if (c->baseline == EVAL_OUTCOME_FAIL &&
            c->candidate == EVAL_OUTCOME_PASS) {
            r.improvements++;
        }
        if (decided_outcome(c->baseline) &&
            c->candidate == EVAL_OUTCOME_ABSTAIN) {
            r.new_abstentions++;
        }
        if (c->baseline == EVAL_OUTCOME_ABSTAIN &&
            decided_outcome(c->candidate)) {
            r.resolved_abstentions++;
        }
    }
    if (eval_evolution_summary(eval, EVAL_ROLE_BASELINE, &base) != 0 ||
        eval_evolution_summary(eval, EVAL_ROLE_CANDIDATE, &cand) != 0) {
        return -1;
    }
    /* Score delta is suite-wide even for a family-filtered report:
     * the family counts show where movement happened, the delta
     * shows what the whole held-out score did. */
    r.score_delta_milli = cand.score_milli - base.score_milli;
    *out = r;
    return 0;
}

int eval_evolution_observe(EvalEvolution* eval, int confidence_milli,
                           int correct) {
    EvalObservation* o;
    if (!eval) return -1;
    if (confidence_milli < 0 || confidence_milli > 1000) return -1;
    if (correct != 1 && correct != 0 && correct != -1) return -1;
    if (eval->observation_count >= EVAL_EVOLUTION_MAX_OBSERVATIONS) return -1;
    o = &eval->observations[eval->observation_count++];
    o->confidence_milli = confidence_milli;
    o->correct = correct;
    return 0;
}

int eval_evolution_calibration(const EvalEvolution* eval, int min_samples,
                               EvalCalibration* out) {
    EvalCalibration cal;
    long bin_count[EVAL_EVOLUTION_CALIBRATION_BINS];
    long bin_correct[EVAL_EVOLUTION_CALIBRATION_BINS];
    long bin_confidence[EVAL_EVOLUTION_CALIBRATION_BINS];
    long ece_weighted = 0;
    int i, correct_total = 0;
    if (!eval || !out || min_samples < 1) return -1;
    if (eval->observation_count < min_samples) return -1;
    memset(&cal, 0, sizeof(cal));
    memset(bin_count, 0, sizeof(bin_count));
    memset(bin_correct, 0, sizeof(bin_correct));
    memset(bin_confidence, 0, sizeof(bin_confidence));
    cal.observations = eval->observation_count;
    for (i = 0; i < eval->observation_count; i++) {
        const EvalObservation* o = &eval->observations[i];
        int bin;
        if (o->correct < 0) {
            cal.abstained++;
            continue;
        }
        cal.answered++;
        correct_total += o->correct;
        bin = o->confidence_milli / 100;
        if (bin >= EVAL_EVOLUTION_CALIBRATION_BINS) {
            bin = EVAL_EVOLUTION_CALIBRATION_BINS - 1;
        }
        bin_count[bin]++;
        bin_correct[bin] += o->correct;
        bin_confidence[bin] += o->confidence_milli;
    }
    cal.coverage_milli = (cal.answered * 1000) / cal.observations;
    cal.abstention_rate_milli = (cal.abstained * 1000) / cal.observations;
    cal.answered_accuracy_milli =
        cal.answered > 0 ? (correct_total * 1000) / cal.answered : -1;
    if (cal.answered == 0) {
        cal.ece_milli = -1;
    } else {
        for (i = 0; i < EVAL_EVOLUTION_CALIBRATION_BINS; i++) {
            long accuracy, confidence, gap;
            if (bin_count[i] == 0) continue;
            accuracy = (bin_correct[i] * 1000) / bin_count[i];
            confidence = bin_confidence[i] / bin_count[i];
            gap = accuracy > confidence ? accuracy - confidence
                                        : confidence - accuracy;
            ece_weighted += gap * bin_count[i];
        }
        cal.ece_milli = (int)(ece_weighted / cal.answered);
    }
    *out = cal;
    return 0;
}

const EvalCase* eval_evolution_get(const EvalEvolution* eval,
                                   const char* id) {
    return find_case_const(eval, id);
}

const char* eval_split_name(EvalSplit split) {
    switch (split) {
        case EVAL_SPLIT_TRAIN: return "train";
        case EVAL_SPLIT_DEVELOPMENT: return "development";
        case EVAL_SPLIT_HELD_OUT: return "held_out";
        default: return "unknown";
    }
}

const char* eval_outcome_name(EvalOutcome outcome) {
    switch (outcome) {
        case EVAL_OUTCOME_PASS: return "pass";
        case EVAL_OUTCOME_FAIL: return "fail";
        case EVAL_OUTCOME_ABSTAIN: return "abstain";
        case EVAL_OUTCOME_INCONCLUSIVE: return "inconclusive";
        default: return "none";
    }
}
