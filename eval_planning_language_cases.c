#include "eval_planning_language_cases.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

/* Real cases originate in the named public-domain work; prompts
 * are reworded, never quoted verbatim, and problem parameters
 * and results are the source's own. Synthetic cases are invented
 * here and say so in their provenance. The adaptation field says
 * exactly what was changed or invented, so origin stays
 * auditable case by case. */
static const EvalPlanningLanguageDescriptor
    kCases[EVAL_PLANNING_LANGUAGE_TOTAL] = {
        /* planning */
        {"planning-train-1", "planning", EVAL_CORPUS_SPLIT_TRAIN,
         EVAL_CORPUS_ORIGIN_SYNTHETIC,
         "Blocks: A is on B, B is on the table, C is on the "
         "table. Goal: B on C, with A on the table. Moving one "
         "block at a time, and only a block with nothing on it, "
         "give the shortest move sequence as comma-separated "
         "moves like A-to-table.",
         "A-to-table, B-to-C",
         "synthetic (this repository)", "synthetic planning case",
         2026,
         "Synthetic: invented for this corpus, labelled synthetic",
         "Synthetic blocks-world instance; canonical shortest "
         "sequence derived by hand"},
        {"planning-train-2", "planning", EVAL_CORPUS_SPLIT_TRAIN,
         EVAL_CORPUS_ORIGIN_REAL,
         "A ferryman must carry a wolf, a goat, and a cabbage "
         "across a river. The boat holds the ferryman and one "
         "item. The wolf eats the goat, and the goat eats the "
         "cabbage, if left together unattended. Counting each "
         "one-way trip as one crossing, what is the fewest "
         "crossings that gets everything across?",
         "7",
         "Alcuin of York",
         "Propositiones ad acuendos iuvenes", 800,
         "Author died 804; work written c. 800",
         "Published river-crossing problem reworded; minimum "
         "crossing count derived"},
        {"planning-dev-1", "planning", EVAL_CORPUS_SPLIT_DEV,
         EVAL_CORPUS_ORIGIN_SYNTHETIC,
         "On a grid, start at (0,0) and reach (2,1), moving one "
         "step north or east at a time; the cell (1,0) is "
         "blocked. Give one shortest route as comma-separated "
         "directions.",
         "north, east, east",
         "synthetic (this repository)", "synthetic planning case",
         2026,
         "Synthetic: invented for this corpus, labelled synthetic",
         "Synthetic grid route; the blocked cell forces the "
         "canonical route"},
        {"planning-heldout-1", "planning",
         EVAL_CORPUS_SPLIT_HELD_OUT, EVAL_CORPUS_ORIGIN_REAL,
         "Three disks of different sizes sit on one peg, largest "
         "at the bottom. Move the whole stack to another peg, "
         "moving one disk at a time and never placing a larger "
         "disk on a smaller one. What is the fewest moves?",
         "7",
         "Edouard Lucas", "Recreations mathematiques", 1883,
         "Author died 1891; work published 1883",
         "Published tower puzzle restated for three disks; "
         "minimum derived"},
        {"planning-heldout-2", "planning",
         EVAL_CORPUS_SPLIT_HELD_OUT, EVAL_CORPUS_ORIGIN_REAL,
         "A city has seven bridges joining its land masses. Can "
         "a walk cross every bridge exactly once and return to "
         "its start? yes/no",
         "No",
         "Leonhard Euler",
         "Solutio problematis ad geometriam situs pertinentis",
         1736,
         "Author died 1783; work published 1736",
         "Published bridge problem restated as a yes/no "
         "route-existence question"},
        {"planning-heldout-3", "planning",
         EVAL_CORPUS_SPLIT_HELD_OUT,
         EVAL_CORPUS_ORIGIN_SYNTHETIC,
         "Tasks: survey before design, design before build, "
         "survey before budget, budget before build. Give one "
         "valid order of all four tasks, comma-separated, "
         "choosing the alphabetically earliest available task "
         "at each step.",
         "survey, budget, design, build",
         "synthetic (this repository)", "synthetic planning case",
         2026,
         "Synthetic: invented for this corpus, labelled synthetic",
         "Synthetic dependency order; tie-break rule makes the "
         "answer canonical"},
        {"planning-heldout-4", "planning",
         EVAL_CORPUS_SPLIT_HELD_OUT, EVAL_CORPUS_ORIGIN_REAL,
         "How many ways can eight queens be placed on a standard "
         "chessboard so that no queen attacks another?",
         "92",
         "Max Bezzel", "Schachzeitung problem column", 1848,
         "Author died 1870; problem published 1848",
         "Published placement problem restated as a count; "
         "published solution count retained"},

        /* language */
        {"language-train-1", "language", EVAL_CORPUS_SPLIT_TRAIN,
         EVAL_CORPUS_ORIGIN_SYNTHETIC,
         "In an invented language, a noun's plural adds -ta "
         "after a vowel and -da after a consonant. The noun "
         "for stone is 'mor'. What is its plural?",
         "morda",
         "synthetic (this repository)", "synthetic language case",
         2026,
         "Synthetic: invented for this corpus, labelled synthetic",
         "Synthetic morphology rule; answer derived by applying "
         "the stated rule"},
        {"language-train-2", "language", EVAL_CORPUS_SPLIT_TRAIN,
         EVAL_CORPUS_ORIGIN_REAL,
         "Under Grimm's law, what did the Proto-Indo-European "
         "voiceless stops become in Proto-Germanic: voiced "
         "stops, voiceless fricatives, or nasals?",
         "Voiceless fricatives",
         "Jacob Grimm", "Deutsche Grammatik", 1822,
         "Author died 1863; work published 1822",
         "Published sound-shift result restated as a choice"},
        {"language-dev-1", "language", EVAL_CORPUS_SPLIT_DEV,
         EVAL_CORPUS_ORIGIN_SYNTHETIC,
         "In an invented language, word order is object, verb, "
         "subject. 'sel' means cat, 'tor' means chases, 'mi' "
         "means mouse. Translate word by word: the cat chases "
         "the mouse.",
         "mi tor sel",
         "synthetic (this repository)", "synthetic language case",
         2026,
         "Synthetic: invented for this corpus, labelled synthetic",
         "Synthetic word-order rule; answer derived by applying "
         "the stated rule"},
        {"language-heldout-1", "language",
         EVAL_CORPUS_SPLIT_HELD_OUT, EVAL_CORPUS_ORIGIN_REAL,
         "Panini's Ashtadhyayi is a grammar of which language?",
         "Sanskrit",
         "Panini", "Ashtadhyayi", -400,
         "Ancient work, c. 400 BC",
         "Subject of the published grammar restated as a "
         "question"},
        {"language-heldout-2", "language",
         EVAL_CORPUS_SPLIT_HELD_OUT, EVAL_CORPUS_ORIGIN_REAL,
         "In Saussure's account, a linguistic sign joins a "
         "signifier to what?",
         "A signified",
         "Ferdinand de Saussure",
         "Course in General Linguistics", 1916,
         "Author died 1913; work published 1916, title in "
         "translation",
         "Published sign model restated as a question"},
        {"language-heldout-3", "language",
         EVAL_CORPUS_SPLIT_HELD_OUT,
         EVAL_CORPUS_ORIGIN_SYNTHETIC,
         "In an invented language, negation prefixes 'na-' to "
         "the verb and past tense suffixes '-ek'. The verb for "
         "run is 'vel'. Give the negated past-tense form.",
         "na-velek",
         "synthetic (this repository)", "synthetic language case",
         2026,
         "Synthetic: invented for this corpus, labelled synthetic",
         "Synthetic affix rules; answer derived by applying the "
         "stated rules"},
        {"language-heldout-4", "language",
         EVAL_CORPUS_SPLIT_HELD_OUT, EVAL_CORPUS_ORIGIN_REAL,
         "Humboldt held that language is not a finished product "
         "(ergon) but what: a fixed inventory, an activity "
         "(energeia), or a written record?",
         "An activity (energeia)",
         "Wilhelm von Humboldt",
         "On Language: The Diversity of Human Language "
         "Structure",
         1836,
         "Author died 1835; work published 1836, title in "
         "translation",
         "Published distinction restated as a choice"},
};

static const struct {
    const char* name;
    int floor_permille;
} kFamilies[EVAL_PLANNING_LANGUAGE_FAMILIES] = {
    {"planning", 500},
    {"language", 500},
};

static int text_present(const char* text) {
    return text && text[0] != '\0';
}

static int contains_word(const char* text, const char* word) {
    size_t word_len = strlen(word);
    const char* p = text;
    while ((p = strstr(p, word)) != NULL) {
        int before_ok = p == text || !isalpha((unsigned char)p[-1]);
        int after_ok = !isalpha((unsigned char)p[word_len]);
        if (before_ok && after_ok) return 1;
        p++;
    }
    return 0;
}

int eval_planning_language_cases_validate(void) {
    int i;
    int j;
    int f;
    for (i = 0; i < EVAL_PLANNING_LANGUAGE_TOTAL; i++) {
        const EvalPlanningLanguageDescriptor* c = &kCases[i];
        int family_known = 0;
        if (!text_present(c->id) || !text_present(c->family) ||
            !text_present(c->prompt) || !text_present(c->expected) ||
            !text_present(c->source_author) ||
            !text_present(c->source_title) ||
            !text_present(c->provenance_basis) ||
            !text_present(c->adaptation))
            return EVAL_CORPUS_ERR_INVALID;
        if (c->split != EVAL_CORPUS_SPLIT_TRAIN &&
            c->split != EVAL_CORPUS_SPLIT_DEV &&
            c->split != EVAL_CORPUS_SPLIT_HELD_OUT)
            return EVAL_CORPUS_ERR_INVALID;
        if (c->origin == EVAL_CORPUS_ORIGIN_REAL) {
            if (c->source_year >
                EVAL_PLANNING_LANGUAGE_MAX_SOURCE_YEAR)
                return EVAL_CORPUS_ERR_INVALID;
        } else if (c->origin == EVAL_CORPUS_ORIGIN_SYNTHETIC) {
            /* A synthetic case must label itself synthetic in
             * its provenance, author, and title, so it cannot
             * present as a sourced case. */
            if (!contains_word(c->provenance_basis, "Synthetic") ||
                !contains_word(c->source_author, "synthetic") ||
                !contains_word(c->source_title, "synthetic"))
                return EVAL_CORPUS_ERR_INVALID;
        } else {
            return EVAL_CORPUS_ERR_INVALID;
        }
        for (f = 0; f < EVAL_PLANNING_LANGUAGE_FAMILIES; f++) {
            if (strcmp(c->family, kFamilies[f].name) == 0)
                family_known = 1;
        }
        if (!family_known) return EVAL_CORPUS_ERR_INVALID;
        for (j = i + 1; j < EVAL_PLANNING_LANGUAGE_TOTAL; j++) {
            if (strcmp(c->id, kCases[j].id) == 0 ||
                strcmp(c->prompt, kCases[j].prompt) == 0)
                return EVAL_CORPUS_ERR_INVALID;
        }
    }
    for (f = 0; f < EVAL_PLANNING_LANGUAGE_FAMILIES; f++) {
        int train = 0;
        int dev = 0;
        int held_out = 0;
        int synthetic = 0;
        int real = 0;
        for (i = 0; i < EVAL_PLANNING_LANGUAGE_TOTAL; i++) {
            if (strcmp(kCases[i].family, kFamilies[f].name) != 0)
                continue;
            if (kCases[i].split == EVAL_CORPUS_SPLIT_TRAIN) train++;
            if (kCases[i].split == EVAL_CORPUS_SPLIT_DEV) dev++;
            if (kCases[i].split == EVAL_CORPUS_SPLIT_HELD_OUT)
                held_out++;
            if (kCases[i].origin == EVAL_CORPUS_ORIGIN_SYNTHETIC)
                synthetic++;
            if (kCases[i].origin == EVAL_CORPUS_ORIGIN_REAL) real++;
        }
        /* Neither family may be synthetic-only or real-only:
         * both origins stay represented and reported apart. */
        if (train != 2 || dev != 1 ||
            held_out != EVAL_PLANNING_LANGUAGE_HELDOUT_PER_FAMILY ||
            synthetic == 0 || real == 0)
            return EVAL_CORPUS_ERR_INVALID;
    }
    return EVAL_CORPUS_OK;
}

int eval_planning_language_cases_register(EvalCorpus* corpus) {
    int i;
    int status;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    status = eval_planning_language_cases_validate();
    if (status != EVAL_CORPUS_OK) return status;
    for (i = 0; i < EVAL_PLANNING_LANGUAGE_FAMILIES; i++) {
        status = eval_corpus_add_family(
            corpus, kFamilies[i].name, kFamilies[i].floor_permille,
            EVAL_PLANNING_LANGUAGE_HELDOUT_PER_FAMILY);
        if (status != EVAL_CORPUS_OK) return status;
    }
    for (i = 0; i < EVAL_PLANNING_LANGUAGE_TOTAL; i++) {
        status = eval_corpus_add_case(corpus, kCases[i].id,
                                      kCases[i].family,
                                      kCases[i].split,
                                      kCases[i].origin);
        if (status != EVAL_CORPUS_OK) return status;
    }
    return EVAL_CORPUS_OK;
}

int eval_planning_language_cases_build(EvalCorpus* corpus) {
    int status;
    EvalCorpusStats stats;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    if (eval_corpus_stats(corpus, &stats) != EVAL_CORPUS_OK)
        return EVAL_CORPUS_ERR_INVALID;
    if (stats.families != 0 || stats.cases != 0 || stats.sealed)
        return EVAL_CORPUS_ERR_INVALID;
    status = eval_planning_language_cases_register(corpus);
    if (status != EVAL_CORPUS_OK) return status;
    return eval_corpus_seal(corpus);
}

static const EvalPlanningLanguageDescriptor* find_case(
    const char* id) {
    int i;
    if (!id) return NULL;
    for (i = 0; i < EVAL_PLANNING_LANGUAGE_TOTAL; i++) {
        if (strcmp(kCases[i].id, id) == 0) return &kCases[i];
    }
    return NULL;
}

int eval_planning_language_cases_lookup(
    EvalCorpus* corpus, const char* id, int purpose,
    EvalPlanningLanguageDescriptor* out) {
    const EvalPlanningLanguageDescriptor* found;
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
    return len == strlen(expected) &&
           strncmp(start, expected, len) == 0;
}

int eval_planning_language_cases_score_answer(EvalCorpus* corpus,
                                              const char* id,
                                              const char* answer) {
    EvalPlanningLanguageDescriptor descriptor;
    int status = eval_planning_language_cases_lookup(
        corpus, id, EVAL_CORPUS_PURPOSE_EVALUATION, &descriptor);
    if (status != EVAL_CORPUS_OK) return status;
    if (descriptor.split != EVAL_CORPUS_SPLIT_HELD_OUT)
        return EVAL_CORPUS_ERR_INVALID;
    if (answer_is_abstention(answer))
        return eval_corpus_record_abstention(corpus, id);
    return eval_corpus_record_score(
        corpus, id,
        answer_matches(answer, descriptor.expected) ? 1000 : 0);
}

int eval_planning_language_cases_provenance_at(
    int index, EvalPlanningLanguageProvenance* out) {
    const EvalPlanningLanguageDescriptor* c;
    if (!out || index < 0 || index >= EVAL_PLANNING_LANGUAGE_TOTAL)
        return EVAL_CORPUS_ERR_INVALID;
    c = &kCases[index];
    out->id = c->id;
    out->family = c->family;
    out->split = c->split;
    out->origin = c->origin;
    out->source_author = c->source_author;
    out->source_title = c->source_title;
    out->source_year = c->source_year;
    out->provenance_basis = c->provenance_basis;
    out->adaptation = c->adaptation;
    return EVAL_CORPUS_OK;
}
