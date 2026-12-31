#include "eval_cases.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

static const EvalCaseDescriptor kCases[EVAL_CASES_TOTAL] = {
    {"reasoning-train-1", "reasoning", EVAL_CORPUS_SPLIT_TRAIN, "All bloops are razzies. All "
        "razzies are lazzies. Are all bloops lazzies? yes/no", "yes"},
    {"reasoning-train-2", "reasoning", EVAL_CORPUS_SPLIT_TRAIN, "A is taller than B. B is taller "
        "than C. Who is shortest? A/B/C", "C"},
    {"reasoning-dev-1", "reasoning", EVAL_CORPUS_SPLIT_DEV, "If it rains, the ground is wet. The "
        "ground is wet. Does it follow that it rained? yes/no", "no"},
    {"reasoning-heldout-1", "reasoning", EVAL_CORPUS_SPLIT_HELD_OUT, "No cats are dogs. All dogs "
        "are mammals. Can a cat be a mammal? yes/no", "yes"},
    {"reasoning-heldout-2", "reasoning", EVAL_CORPUS_SPLIT_HELD_OUT, "X is before Y. Y is before "
        "Z. Is X before Z? yes/no", "yes"},
    {"reasoning-heldout-3", "reasoning", EVAL_CORPUS_SPLIT_HELD_OUT, "Every prime greater than 2 "
        "is odd. 9 is odd. Is 9 prime? yes/no", "no"},
    {"reasoning-heldout-4", "reasoning", EVAL_CORPUS_SPLIT_HELD_OUT, "A box contains only red or "
        "blue balls. A ball is not red. What color is it?", "blue"},
    {"planning-train-1", "planning", EVAL_CORPUS_SPLIT_TRAIN, "Goal: tea. Steps available: boil "
        "water, pour, steep. First step?", "boil water"},
    {"planning-train-2", "planning", EVAL_CORPUS_SPLIT_TRAIN, "You must unlock the door before "
        "opening it. Can you open a locked door first? yes/no", "no"},
    {"planning-dev-1", "planning", EVAL_CORPUS_SPLIT_DEV, "Tasks A(2min) then B(3min) sequential. "
        "Total minutes?", "5"},
    {"planning-heldout-1", "planning", EVAL_CORPUS_SPLIT_HELD_OUT, "A depends on B, B depends on "
        "C. Which runs first? A/B/C", "C"},
    {"planning-heldout-2", "planning", EVAL_CORPUS_SPLIT_HELD_OUT, "Two independent 4-minute tasks "
        "in parallel. Elapsed minutes?", "4"},
    {"planning-heldout-3", "planning", EVAL_CORPUS_SPLIT_HELD_OUT, "Plan failed at step 2 of 5. "
        "Retry from step 2 or restart at 1 if steps are idempotent? retry/restart", "retry"},
    {"planning-heldout-4", "planning", EVAL_CORPUS_SPLIT_HELD_OUT, "Goal reached and verified. "
        "Next action: stop or continue?", "stop"},
    {"language-train-1", "language", EVAL_CORPUS_SPLIT_TRAIN, "Synonym of 'rapid'? slow/fast",
        "fast"},
    {"language-train-2", "language", EVAL_CORPUS_SPLIT_TRAIN, "Plural of 'child'?", "children"},
    {"language-dev-1", "language", EVAL_CORPUS_SPLIT_DEV, "Antonym of 'ancient'?", "modern"},
    {"language-heldout-1", "language", EVAL_CORPUS_SPLIT_HELD_OUT, "Past tense of 'teach'?",
        "taught"},
    {"language-heldout-2", "language", EVAL_CORPUS_SPLIT_HELD_OUT, "Which is a noun: run, "
        "happiness, quickly?", "happiness"},
    {"language-heldout-3", "language", EVAL_CORPUS_SPLIT_HELD_OUT, "Opposite of 'scarce'?",
        "abundant"},
    {"language-heldout-4", "language", EVAL_CORPUS_SPLIT_HELD_OUT, "Comparative of 'good'?",
        "better"},
    {"math-train-1", "math", EVAL_CORPUS_SPLIT_TRAIN, "7 + 8 = ?", "15"},
    {"math-train-2", "math", EVAL_CORPUS_SPLIT_TRAIN, "9 * 6 = ?", "54"},
    {"math-dev-1", "math", EVAL_CORPUS_SPLIT_DEV, "100 / 4 = ?", "25"},
    {"math-heldout-1", "math", EVAL_CORPUS_SPLIT_HELD_OUT, "15% of 200 = ?", "30"},
    {"math-heldout-2", "math", EVAL_CORPUS_SPLIT_HELD_OUT, "Next prime after 13?", "17"},
    {"math-heldout-3", "math", EVAL_CORPUS_SPLIT_HELD_OUT, "2^10 = ?", "1024"},
    {"math-heldout-4", "math", EVAL_CORPUS_SPLIT_HELD_OUT, "sqrt(144) = ?", "12"},
};

static const struct {
    const char* name;
    int floor_permille;
} kFamilies[EVAL_CASES_FAMILIES] = {
    {"reasoning", 500},
    {"planning", 500},
    {"language", 500},
    {"math", 500},
};

int eval_cases_register(EvalCorpus* corpus) {
    int i;
    int status;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    for (i = 0; i < EVAL_CASES_FAMILIES; i++) {
        status = eval_corpus_add_family(corpus, kFamilies[i].name,
                                        kFamilies[i].floor_permille,
                                        EVAL_CASES_HELDOUT_PER_FAMILY);
        if (status != EVAL_CORPUS_OK) return status;
    }
    for (i = 0; i < EVAL_CASES_TOTAL; i++) {
        status = eval_corpus_add_case(corpus, kCases[i].id,
                                      kCases[i].family, kCases[i].split,
                                      EVAL_CORPUS_ORIGIN_SYNTHETIC);
        if (status != EVAL_CORPUS_OK) return status;
    }
    return EVAL_CORPUS_OK;
}

int eval_cases_build(EvalCorpus* corpus) {
    int status;
    EvalCorpusStats stats;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    if (eval_corpus_stats(corpus, &stats) != EVAL_CORPUS_OK)
        return EVAL_CORPUS_ERR_INVALID;
    if (stats.families != 0 || stats.cases != 0 || stats.sealed)
        return EVAL_CORPUS_ERR_INVALID;
    status = eval_cases_register(corpus);
    if (status != EVAL_CORPUS_OK) return status;
    return eval_corpus_seal(corpus);
}

static const EvalCaseDescriptor* find_case(const char* id) {
    int i;
    if (!id) return NULL;
    for (i = 0; i < EVAL_CASES_TOTAL; i++) {
        if (strcmp(kCases[i].id, id) == 0) return &kCases[i];
    }
    return NULL;
}

int eval_cases_lookup(EvalCorpus* corpus, const char* id, int purpose,
                      EvalCaseDescriptor* out) {
    const EvalCaseDescriptor* found;
    EvalCorpusCaseInfo info;
    int status;
    if (!corpus || !id || !out) return EVAL_CORPUS_ERR_INVALID;
    found = find_case(id);
    if (!found) return EVAL_CORPUS_ERR_NOT_FOUND;
    status = eval_corpus_access(corpus, id, purpose, &info);
    if (status != EVAL_CORPUS_OK) return status;
    *out = *found;
    return EVAL_CORPUS_OK;
}

static int answer_is_abstention(const char* answer) {
    const char* p;
    if (!answer) return 1;
    p = answer;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p == '\0') return 1;
    return strcmp(p, "abstain") == 0;
}

static int answer_matches(const char* answer, const char* expected) {
    const char* start = answer;
    const char* end;
    size_t len;
    while (*start && isspace((unsigned char)*start)) start++;
    end = start + strlen(start);
    while (end > start && isspace((unsigned char)end[-1])) end--;
    len = (size_t)(end - start);
    return len == strlen(expected) && strncmp(start, expected, len) == 0;
}

int eval_cases_score_answer(EvalCorpus* corpus, const char* id,
                            const char* answer) {
    EvalCaseDescriptor descriptor;
    int status = eval_cases_lookup(corpus, id,
                                   EVAL_CORPUS_PURPOSE_EVALUATION,
                                   &descriptor);
    if (status != EVAL_CORPUS_OK) return status;
    if (descriptor.split != EVAL_CORPUS_SPLIT_HELD_OUT)
        return EVAL_CORPUS_ERR_INVALID;
    if (answer_is_abstention(answer))
        return eval_corpus_record_abstention(corpus, id);
    return eval_corpus_record_score(
        corpus, id, answer_matches(answer, descriptor.expected) ? 1000 : 0);
}
