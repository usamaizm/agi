#include "eval_corpus.h"
#include "memory_safety.h"

#include <stdint.h>
#include <string.h>

static int valid_label(const char* s, int max) {
    size_t n;
    size_t i;
    if (!s) return 0;
    n = strlen(s);
    if (n == 0 || n >= (size_t)max) return 0;
    for (i = 0; i < n; i++) {
        char c = s[i];
        int ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                 (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
        if (!ok) return 0;
    }
    return 1;
}

static int find_family(const EvalCorpus* corpus, const char* name) {
    int i;
    for (i = 0; i < corpus->family_count; i++) {
        if (strcmp(corpus->families[i].name, name) == 0) return i;
    }
    return -1;
}

static int find_case(const EvalCorpus* corpus, const char* id) {
    int i;
    for (i = 0; i < corpus->case_count; i++) {
        if (strcmp(corpus->cases[i].id, id) == 0) return i;
    }
    return -1;
}

int eval_corpus_init(EvalCorpus* corpus) {
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    memset(corpus, 0, sizeof(*corpus));
    return EVAL_CORPUS_OK;
}

int eval_corpus_add_family(EvalCorpus* corpus, const char* name,
                           int floor_permille, int min_heldout) {
    EvalCorpusFamily* family;
    if (!corpus || !valid_label(name, EVAL_CORPUS_NAME_MAX) ||
        floor_permille < 0 || floor_permille > 1000 || min_heldout < 1 ||
        min_heldout > EVAL_CORPUS_MAX_CASES) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    if (corpus->sealed) return EVAL_CORPUS_ERR_SEALED;
    if (find_family(corpus, name) >= 0) return EVAL_CORPUS_ERR_DUPLICATE;
    if (corpus->family_count >= EVAL_CORPUS_MAX_FAMILIES) {
        return EVAL_CORPUS_ERR_FULL;
    }
    family = &corpus->families[corpus->family_count++];
    memset(family, 0, sizeof(*family));
    safe_strcpy(family->name, name, sizeof(family->name));
    family->floor_permille = floor_permille;
    family->min_heldout = min_heldout;
    return EVAL_CORPUS_OK;
}

int eval_corpus_add_case(EvalCorpus* corpus, const char* id,
                         const char* family, int split, int origin) {
    EvalCorpusCase* entry;
    int family_index;
    if (!corpus || !valid_label(id, EVAL_CORPUS_ID_MAX) ||
        !valid_label(family, EVAL_CORPUS_NAME_MAX) ||
        (split != EVAL_CORPUS_SPLIT_TRAIN && split != EVAL_CORPUS_SPLIT_DEV &&
         split != EVAL_CORPUS_SPLIT_HELD_OUT) ||
        (origin != EVAL_CORPUS_ORIGIN_SYNTHETIC &&
         origin != EVAL_CORPUS_ORIGIN_REAL)) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    if (corpus->sealed) return EVAL_CORPUS_ERR_SEALED;
    family_index = find_family(corpus, family);
    if (family_index < 0) return EVAL_CORPUS_ERR_NOT_FOUND;
    if (find_case(corpus, id) >= 0) return EVAL_CORPUS_ERR_DUPLICATE;
    if (corpus->case_count >= EVAL_CORPUS_MAX_CASES) {
        return EVAL_CORPUS_ERR_FULL;
    }
    entry = &corpus->cases[corpus->case_count++];
    memset(entry, 0, sizeof(*entry));
    safe_strcpy(entry->id, id, sizeof(entry->id));
    entry->family = family_index;
    entry->split = split;
    entry->origin = origin;
    entry->outcome = EVAL_CORPUS_OUTCOME_MISSING;
    return EVAL_CORPUS_OK;
}

static uint64_t fnv1a(uint64_t hash, const unsigned char* data, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        hash ^= (uint64_t)data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

int eval_corpus_seal(EvalCorpus* corpus) {
    static const char hex[] = "0123456789abcdef";
    uint64_t hash = UINT64_C(1469598103934665603);
    int i;
    int j;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    if (corpus->sealed) return EVAL_CORPUS_ERR_SEALED;
    if (corpus->family_count == 0) return EVAL_CORPUS_ERR_INVALID;
    for (i = 0; i < corpus->family_count; i++) {
        int held_out = 0;
        for (j = 0; j < corpus->case_count; j++) {
            if (corpus->cases[j].family == i &&
                corpus->cases[j].split == EVAL_CORPUS_SPLIT_HELD_OUT) {
                held_out++;
            }
        }
        if (held_out < corpus->families[i].min_heldout) {
            return EVAL_CORPUS_ERR_INVALID;
        }
    }
    for (i = 0; i < corpus->case_count; i++) {
        const EvalCorpusCase* entry = &corpus->cases[i];
        unsigned char tag[2];
        if (entry->split != EVAL_CORPUS_SPLIT_HELD_OUT) continue;
        hash = fnv1a(hash, (const unsigned char*)entry->id,
                     strlen(entry->id) + 1);
        hash = fnv1a(hash,
                     (const unsigned char*)corpus->families[entry->family].name,
                     strlen(corpus->families[entry->family].name) + 1);
        tag[0] = (unsigned char)entry->split;
        tag[1] = (unsigned char)entry->origin;
        hash = fnv1a(hash, tag, sizeof(tag));
    }
    for (i = 0; i < 16; i++) {
        corpus->heldout_digest[i] = hex[(hash >> (60 - 4 * i)) & 0xf];
    }
    corpus->heldout_digest[16] = '\0';
    corpus->sealed = 1;
    return EVAL_CORPUS_OK;
}

const char* eval_corpus_heldout_digest(const EvalCorpus* corpus) {
    if (!corpus || !corpus->sealed) return NULL;
    return corpus->heldout_digest;
}

int eval_corpus_access(EvalCorpus* corpus, const char* id, int purpose,
                       EvalCorpusCaseInfo* out) {
    const EvalCorpusCase* entry;
    int index;
    if (!corpus || !out || !valid_label(id, EVAL_CORPUS_ID_MAX) ||
        (purpose != EVAL_CORPUS_PURPOSE_TRAINING &&
         purpose != EVAL_CORPUS_PURPOSE_EVALUATION)) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    index = find_case(corpus, id);
    if (index < 0) return EVAL_CORPUS_ERR_NOT_FOUND;
    entry = &corpus->cases[index];
    if (entry->split == EVAL_CORPUS_SPLIT_HELD_OUT) {
        if (purpose == EVAL_CORPUS_PURPOSE_TRAINING) {
            corpus->leakage_count++;
            return EVAL_CORPUS_ERR_LEAKAGE;
        }
        if (!corpus->sealed) {
            corpus->premature_count++;
            return EVAL_CORPUS_ERR_NOT_SEALED;
        }
    }
    memset(out, 0, sizeof(*out));
    safe_strcpy(out->id, entry->id, sizeof(out->id));
    safe_strcpy(out->family, corpus->families[entry->family].name, sizeof(out->family));
    out->split = entry->split;
    out->origin = entry->origin;
    return EVAL_CORPUS_OK;
}

static int record_outcome(EvalCorpus* corpus, const char* id, int outcome,
                          int score_permille) {
    EvalCorpusCase* entry;
    int index;
    if (!corpus || !valid_label(id, EVAL_CORPUS_ID_MAX)) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    if (!corpus->sealed) return EVAL_CORPUS_ERR_NOT_SEALED;
    index = find_case(corpus, id);
    if (index < 0) return EVAL_CORPUS_ERR_NOT_FOUND;
    entry = &corpus->cases[index];
    if (entry->split != EVAL_CORPUS_SPLIT_HELD_OUT) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    if (entry->outcome != EVAL_CORPUS_OUTCOME_MISSING) {
        return EVAL_CORPUS_ERR_DUPLICATE;
    }
    entry->outcome = outcome;
    entry->score_permille = score_permille;
    return EVAL_CORPUS_OK;
}

int eval_corpus_record_score(EvalCorpus* corpus, const char* id,
                             int score_permille) {
    if (score_permille < 0 || score_permille > 1000) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    return record_outcome(corpus, id, EVAL_CORPUS_OUTCOME_SCORED,
                          score_permille);
}

int eval_corpus_record_abstention(EvalCorpus* corpus, const char* id) {
    return record_outcome(corpus, id, EVAL_CORPUS_OUTCOME_ABSTAINED, 0);
}

int eval_corpus_clear_outcomes(EvalCorpus* corpus) {
    int i;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    if (!corpus->sealed) return EVAL_CORPUS_ERR_NOT_SEALED;
    for (i = 0; i < corpus->case_count; i++) {
        corpus->cases[i].outcome = EVAL_CORPUS_OUTCOME_MISSING;
        corpus->cases[i].score_permille = 0;
    }
    corpus->run_count++;
    return EVAL_CORPUS_OK;
}

int eval_corpus_family_report(const EvalCorpus* corpus, const char* family,
                              int threshold_permille,
                              EvalCorpusFamilyReport* out) {
    EvalCorpusFamilyReport report;
    long score_sum = 0;
    int index;
    int i;
    if (!corpus || !out || !valid_label(family, EVAL_CORPUS_NAME_MAX) ||
        threshold_permille < 0 || threshold_permille > 1000) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    index = find_family(corpus, family);
    if (index < 0) return EVAL_CORPUS_ERR_NOT_FOUND;
    memset(&report, 0, sizeof(report));
    report.floor_permille = corpus->families[index].floor_permille;
    for (i = 0; i < corpus->case_count; i++) {
        const EvalCorpusCase* entry = &corpus->cases[i];
        if (entry->family != index ||
            entry->split != EVAL_CORPUS_SPLIT_HELD_OUT) {
            continue;
        }
        report.held_out++;
        if (entry->origin == EVAL_CORPUS_ORIGIN_SYNTHETIC) {
            report.synthetic_heldout++;
        } else {
            report.real_heldout++;
        }
        if (entry->outcome == EVAL_CORPUS_OUTCOME_SCORED) {
            report.answered++;
            score_sum += entry->score_permille;
            if (entry->score_permille >= threshold_permille) {
                report.threshold_pass++;
            }
        } else if (entry->outcome == EVAL_CORPUS_OUTCOME_ABSTAINED) {
            report.abstained++;
        } else {
            report.missing++;
        }
    }
    report.continuous_permille =
        report.held_out > 0 ? (int)(score_sum / report.held_out) : 0;
    report.floor_met =
        report.held_out >= corpus->families[index].min_heldout &&
        report.continuous_permille >= report.floor_permille;
    report.synthetic_only =
        report.held_out > 0 && report.real_heldout == 0;
    *out = report;
    return EVAL_CORPUS_OK;
}

int eval_corpus_score(const EvalCorpus* corpus, int threshold_permille,
                      int max_abstain_permille, EvalCorpusReport* out) {
    EvalCorpusReport report;
    long score_sum = 0;
    int i;
    if (!corpus || !out || threshold_permille < 0 ||
        threshold_permille > 1000 || max_abstain_permille < 0 ||
        max_abstain_permille > 1000) {
        return EVAL_CORPUS_ERR_INVALID;
    }
    if (!corpus->sealed) return EVAL_CORPUS_ERR_NOT_SEALED;
    memset(&report, 0, sizeof(report));
    report.leakage_count = corpus->leakage_count;
    for (i = 0; i < corpus->case_count; i++) {
        const EvalCorpusCase* entry = &corpus->cases[i];
        if (entry->split != EVAL_CORPUS_SPLIT_HELD_OUT) continue;
        report.held_out++;
        if (entry->origin == EVAL_CORPUS_ORIGIN_SYNTHETIC) {
            report.synthetic_heldout++;
        } else {
            report.real_heldout++;
        }
        if (entry->outcome == EVAL_CORPUS_OUTCOME_SCORED) {
            report.answered++;
            score_sum += entry->score_permille;
            if (entry->score_permille >= threshold_permille) {
                report.threshold_pass++;
            }
        } else if (entry->outcome == EVAL_CORPUS_OUTCOME_ABSTAINED) {
            report.abstained++;
        } else {
            report.missing++;
        }
    }
    report.continuous_permille =
        report.held_out > 0 ? (int)(score_sum / report.held_out) : 0;
    report.answered_permille =
        report.answered > 0 ? (int)(score_sum / report.answered) : -1;
    report.threshold_rate_permille =
        report.held_out > 0
            ? (int)((long)report.threshold_pass * 1000 / report.held_out)
            : 0;
    for (i = 0; i < corpus->family_count; i++) {
        EvalCorpusFamilyReport family;
        if (eval_corpus_family_report(corpus, corpus->families[i].name,
                                      threshold_permille, &family) ==
                EVAL_CORPUS_OK &&
            !family.floor_met) {
            report.families_below_floor++;
        }
    }
    report.verdict_pass =
        report.leakage_count == 0 && report.missing == 0 &&
        report.families_below_floor == 0 && report.held_out > 0 &&
        (long)report.abstained * 1000 <=
            (long)max_abstain_permille * report.held_out;
    *out = report;
    return EVAL_CORPUS_OK;
}

int eval_corpus_stats(const EvalCorpus* corpus, EvalCorpusStats* out) {
    EvalCorpusStats stats;
    int i;
    if (!corpus || !out) return EVAL_CORPUS_ERR_INVALID;
    memset(&stats, 0, sizeof(stats));
    stats.families = corpus->family_count;
    stats.cases = corpus->case_count;
    stats.sealed = corpus->sealed;
    stats.leakage_count = corpus->leakage_count;
    stats.premature_count = corpus->premature_count;
    stats.run_count = corpus->run_count;
    for (i = 0; i < corpus->case_count; i++) {
        if (corpus->cases[i].split == EVAL_CORPUS_SPLIT_TRAIN) {
            stats.train++;
        } else if (corpus->cases[i].split == EVAL_CORPUS_SPLIT_DEV) {
            stats.dev++;
        } else {
            stats.held_out++;
        }
        if (corpus->cases[i].origin == EVAL_CORPUS_ORIGIN_SYNTHETIC) {
            stats.synthetic++;
        } else {
            stats.real++;
        }
    }
    *out = stats;
    return EVAL_CORPUS_OK;
}
