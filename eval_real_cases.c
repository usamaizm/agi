#include "eval_real_cases.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

/* Every case originates in the named public-domain work. Prompts
 * are reworded, never quoted verbatim; problem parameters and
 * results are the source's own. The adaptation field says exactly
 * what was changed, so "real" stays auditable. */
static const EvalRealCaseDescriptor kCases[EVAL_REAL_CASES_TOTAL] = {
    /* logic */
    {"logic-train-1", "logic", EVAL_CORPUS_SPLIT_TRAIN,
     "Babies are illogical. Nobody is despised who can manage a "
     "crocodile. Illogical persons are despised. What conclusion "
     "follows?",
     "Babies cannot manage crocodiles",
     "Lewis Carroll", "Symbolic Logic", 1896,
     "Author died 1898; work published 1896",
     "Published sorites premises reworded; conclusion derived"},
    {"logic-train-2", "logic", EVAL_CORPUS_SPLIT_TRAIN,
     "Every B is A. Every C is B. What follows about C and A?",
     "Every C is A",
     "Aristotle", "Prior Analytics", -350,
     "Ancient work, c. 350 BC",
     "Syllogistic form (Barbara) restated with letters"},
    {"logic-dev-1", "logic", EVAL_CORPUS_SPLIT_DEV,
     "In an algebra of classes where x denotes a class, what does "
     "x*x simplify to?",
     "x",
     "George Boole", "An Investigation of the Laws of Thought", 1854,
     "Author died 1864; work published 1854",
     "Idempotence law restated as a question"},
    {"logic-heldout-1", "logic", EVAL_CORPUS_SPLIT_HELD_OUT,
     "No ducks waltz. No officers ever decline to waltz. All my "
     "poultry are ducks. What conclusion follows?",
     "My poultry are not officers",
     "Lewis Carroll", "Symbolic Logic", 1896,
     "Author died 1898; work published 1896",
     "Published sorites premises reworded; conclusion derived"},
    {"logic-heldout-2", "logic", EVAL_CORPUS_SPLIT_HELD_OUT,
     "Everyone who is sane can do logic. No lunatics are fit to "
     "serve on a jury. None of your sons can do logic. What "
     "conclusion follows?",
     "None of your sons are fit to serve on a jury",
     "Lewis Carroll", "Symbolic Logic", 1896,
     "Author died 1898; work published 1896",
     "Published sorites premises reworded; conclusion derived"},
    {"logic-heldout-3", "logic", EVAL_CORPUS_SPLIT_HELD_OUT,
     "Every A is B. What follows about things that are not B?",
     "They are not A",
     "Augustus De Morgan", "Formal Logic", 1847,
     "Author died 1871; work published 1847",
     "Contraposition as treated in the source, restated"},
    {"logic-heldout-4", "logic", EVAL_CORPUS_SPLIT_HELD_OUT,
     "A diagram of three overlapping classes divides the plane "
     "into how many regions, counting the outside of all three?",
     "8",
     "John Venn", "Symbolic Logic", 1881,
     "Author died 1923; work published 1881",
     "Class-diagram construction restated as a count"},

    /* geometry */
    {"geometry-train-1", "geometry", EVAL_CORPUS_SPLIT_TRAIN,
     "A triangle has two equal sides. How do the angles at its "
     "base compare?",
     "They are equal",
     "Euclid", "Elements", -300,
     "Ancient work, c. 300 BC",
     "Book I, proposition 5 restated as a question"},
    {"geometry-train-2", "geometry", EVAL_CORPUS_SPLIT_TRAIN,
     "In a right-angled triangle, the square on the hypotenuse "
     "equals what?",
     "The sum of the squares on the other two sides",
     "Euclid", "Elements", -300,
     "Ancient work, c. 300 BC",
     "Book I, proposition 47 restated as a question"},
    {"geometry-dev-1", "geometry", EVAL_CORPUS_SPLIT_DEV,
     "Archimedes proved the ratio of a circle's circumference to "
     "its diameter is less than which fraction?",
     "22/7",
     "Archimedes", "Measurement of a Circle", -250,
     "Ancient work, c. 250 BC",
     "Published upper bound restated as a question"},
    {"geometry-heldout-1", "geometry", EVAL_CORPUS_SPLIT_HELD_OUT,
     "The interior angles of a triangle sum to how many right "
     "angles?",
     "2",
     "Euclid", "Elements", -300,
     "Ancient work, c. 300 BC",
     "Book I, proposition 32 restated as a count"},
    {"geometry-heldout-2", "geometry", EVAL_CORPUS_SPLIT_HELD_OUT,
     "A sphere's volume is what fraction of the volume of its "
     "circumscribing cylinder?",
     "2/3",
     "Archimedes", "On the Sphere and Cylinder", -225,
     "Ancient work, c. 225 BC",
     "Published volume ratio restated as a question"},
    {"geometry-heldout-3", "geometry", EVAL_CORPUS_SPLIT_HELD_OUT,
     "A room is 30 feet long, 12 feet wide, and 12 feet high. A "
     "spider sits in the middle of one end wall, 1 foot from the "
     "ceiling; a fly sits in the middle of the opposite end wall, "
     "1 foot from the floor. Crawling only on the room's surfaces, "
     "what is the shortest distance from spider to fly?",
     "40 feet",
     "Henry Ernest Dudeney", "The Canterbury Puzzles", 1907,
     "Author died 1930; work published 1907",
     "Original problem parameters retained; reworded"},
    {"geometry-heldout-4", "geometry", EVAL_CORPUS_SPLIT_HELD_OUT,
     "In Lobachevsky's geometry, through a point not on a given "
     "line, how many lines parallel to the given line can be "
     "drawn: none, exactly one, or more than one?",
     "More than one",
     "Nikolai Lobachevsky", "On the Principles of Geometry", 1829,
     "Author died 1856; work published 1829",
     "Parallel postulate replacement restated as a question"},

    /* number */
    {"number-train-1", "number", EVAL_CORPUS_SPLIT_TRAIN,
     "Are there finitely many or infinitely many prime numbers?",
     "Infinitely many",
     "Euclid", "Elements", -300,
     "Ancient work, c. 300 BC",
     "Book IX, proposition 20 restated as a question"},
    {"number-train-2", "number", EVAL_CORPUS_SPLIT_TRAIN,
     "A rabbit-pair count follows 1, 1, 2, 3, 5, ..., each term "
     "the sum of the previous two. What is the 12th term?",
     "144",
     "Leonardo Fibonacci", "Liber Abaci", 1202,
     "Author died c. 1250; work published 1202",
     "Rabbit problem restated as its count sequence"},
    {"number-dev-1", "number", EVAL_CORPUS_SPLIT_DEV,
     "What is the product of two negative numbers: positive, "
     "negative, or zero?",
     "Positive",
     "Brahmagupta", "Brahmasphutasiddhanta", 628,
     "Author died c. 668; work published 628",
     "Sign rule restated as a question"},
    {"number-heldout-1", "number", EVAL_CORPUS_SPLIT_HELD_OUT,
     "For a prime p that does not divide a, what is a^(p-1) "
     "modulo p?",
     "1",
     "Pierre de Fermat", "Letter to Bernard Frenicle de Bessy",
     1640,
     "Author died 1665; letter written 1640",
     "Theorem restated in modern notation"},
    {"number-heldout-2", "number", EVAL_CORPUS_SPLIT_HELD_OUT,
     "Can every quintic equation be solved by radicals? yes/no",
     "No",
     "Niels Henrik Abel", "Memoir on algebraic equations", 1824,
     "Author died 1829; work published 1824",
     "Impossibility result restated as a question; title in "
     "translation"},
    {"number-heldout-3", "number", EVAL_CORPUS_SPLIT_HELD_OUT,
     "Can the real numbers be put in one-to-one correspondence "
     "with the natural numbers? yes/no",
     "No",
     "Georg Cantor",
     "On an elementary question in the theory of manifolds", 1891,
     "Author died 1918; work published 1891",
     "Diagonal result restated as a question; title in "
     "translation"},
    {"number-heldout-4", "number", EVAL_CORPUS_SPLIT_HELD_OUT,
     "A set can be put in one-to-one correspondence with a proper "
     "subset of itself. In Dedekind's definition, is it finite or "
     "infinite?",
     "Infinite",
     "Richard Dedekind", "Was sind und was sollen die Zahlen?",
     1888,
     "Author died 1916; work published 1888",
     "Definition of infinite set restated as a question"},

    /* probability */
    {"probability-train-1", "probability", EVAL_CORPUS_SPLIT_TRAIN,
     "What is the sum of the entries in row n of Pascal's "
     "triangle, counting the top row (just 1) as row 0?",
     "2^n",
     "Blaise Pascal", "Traite du triangle arithmetique", 1665,
     "Author died 1662; work published 1665",
     "Row-sum identity restated in modern notation"},
    {"probability-train-2", "probability", EVAL_CORPUS_SPLIT_TRAIN,
     "Two fair dice are thrown. What is the probability that the "
     "sum is 7?",
     "1/6",
     "Gerolamo Cardano", "Liber de Ludo Aleae", 1663,
     "Author died 1576; work published 1663",
     "Dice enumeration restated as a question"},
    {"probability-dev-1", "probability", EVAL_CORPUS_SPLIT_DEV,
     "P(A|B) equals P(B|A) times P(A), divided by what?",
     "P(B)",
     "Thomas Bayes",
     "An Essay towards solving a Problem in the Doctrine of "
     "Chances",
     1763,
     "Author died 1761; work published 1763",
     "Theorem restated in modern notation"},
    {"probability-heldout-1", "probability",
     EVAL_CORPUS_SPLIT_HELD_OUT,
     "An event has happened n times and has never failed. By "
     "Laplace's rule of succession, what is the probability it "
     "happens next time?",
     "(n+1)/(n+2)",
     "Pierre-Simon Laplace",
     "Theorie analytique des probabilites", 1812,
     "Author died 1827; work published 1812",
     "Rule of succession restated in modern notation"},
    {"probability-heldout-2", "probability",
     EVAL_CORPUS_SPLIT_HELD_OUT,
     "As the number of trials grows, the sample frequency of an "
     "event converges in probability to what?",
     "Its probability",
     "Jacob Bernoulli", "Ars Conjectandi", 1713,
     "Author died 1705; work published 1713",
     "Law of large numbers restated as a question"},
    {"probability-heldout-3", "probability",
     EVAL_CORPUS_SPLIT_HELD_OUT,
     "Two equally skilled players interrupt a game for the "
     "stakes: A needs 1 more point to win, B needs 2. What "
     "fraction of the stakes is A's fair share?",
     "3/4",
     "Blaise Pascal and Pierre de Fermat",
     "Correspondence on the problem of points", 1654,
     "Authors died 1662 and 1665; letters written 1654",
     "Canonical problem-of-points case, reworded"},
    {"probability-heldout-4", "probability",
     EVAL_CORPUS_SPLIT_HELD_OUT,
     "For a large number of trials, the binomial distribution is "
     "approximated by which distribution?",
     "Normal distribution",
     "Abraham de Moivre",
     "Approximatio ad summam terminorum binomii", 1733,
     "Author died 1754; work published 1733",
     "Approximation restated with the modern name"},
};

static const struct {
    const char* name;
    int floor_permille;
} kFamilies[EVAL_REAL_CASES_FAMILIES] = {
    {"logic", 500},
    {"geometry", 500},
    {"number", 500},
    {"probability", 500},
};

static int text_present(const char* text) {
    return text && text[0] != '\0';
}

int eval_real_cases_validate(void) {
    int i;
    int j;
    int f;
    for (i = 0; i < EVAL_REAL_CASES_TOTAL; i++) {
        const EvalRealCaseDescriptor* c = &kCases[i];
        int family_known = 0;
        if (!text_present(c->id) || !text_present(c->family) ||
            !text_present(c->prompt) || !text_present(c->expected) ||
            !text_present(c->source_author) ||
            !text_present(c->source_title) ||
            !text_present(c->public_domain_basis) ||
            !text_present(c->adaptation))
            return EVAL_CORPUS_ERR_INVALID;
        if (c->split != EVAL_CORPUS_SPLIT_TRAIN &&
            c->split != EVAL_CORPUS_SPLIT_DEV &&
            c->split != EVAL_CORPUS_SPLIT_HELD_OUT)
            return EVAL_CORPUS_ERR_INVALID;
        if (c->source_year > EVAL_REAL_CASES_MAX_SOURCE_YEAR)
            return EVAL_CORPUS_ERR_INVALID;
        for (f = 0; f < EVAL_REAL_CASES_FAMILIES; f++) {
            if (strcmp(c->family, kFamilies[f].name) == 0)
                family_known = 1;
        }
        if (!family_known) return EVAL_CORPUS_ERR_INVALID;
        for (j = i + 1; j < EVAL_REAL_CASES_TOTAL; j++) {
            if (strcmp(c->id, kCases[j].id) == 0 ||
                strcmp(c->prompt, kCases[j].prompt) == 0)
                return EVAL_CORPUS_ERR_INVALID;
        }
    }
    for (f = 0; f < EVAL_REAL_CASES_FAMILIES; f++) {
        int train = 0;
        int dev = 0;
        int held_out = 0;
        for (i = 0; i < EVAL_REAL_CASES_TOTAL; i++) {
            if (strcmp(kCases[i].family, kFamilies[f].name) != 0)
                continue;
            if (kCases[i].split == EVAL_CORPUS_SPLIT_TRAIN) train++;
            if (kCases[i].split == EVAL_CORPUS_SPLIT_DEV) dev++;
            if (kCases[i].split == EVAL_CORPUS_SPLIT_HELD_OUT)
                held_out++;
        }
        if (train != 2 || dev != 1 ||
            held_out != EVAL_REAL_CASES_HELDOUT_PER_FAMILY)
            return EVAL_CORPUS_ERR_INVALID;
    }
    return EVAL_CORPUS_OK;
}

int eval_real_cases_register(EvalCorpus* corpus) {
    int i;
    int status;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    status = eval_real_cases_validate();
    if (status != EVAL_CORPUS_OK) return status;
    for (i = 0; i < EVAL_REAL_CASES_FAMILIES; i++) {
        status = eval_corpus_add_family(
            corpus, kFamilies[i].name, kFamilies[i].floor_permille,
            EVAL_REAL_CASES_HELDOUT_PER_FAMILY);
        if (status != EVAL_CORPUS_OK) return status;
    }
    for (i = 0; i < EVAL_REAL_CASES_TOTAL; i++) {
        status = eval_corpus_add_case(corpus, kCases[i].id,
                                      kCases[i].family,
                                      kCases[i].split,
                                      EVAL_CORPUS_ORIGIN_REAL);
        if (status != EVAL_CORPUS_OK) return status;
    }
    return EVAL_CORPUS_OK;
}

int eval_real_cases_build(EvalCorpus* corpus) {
    int status;
    EvalCorpusStats stats;
    if (!corpus) return EVAL_CORPUS_ERR_INVALID;
    if (eval_corpus_stats(corpus, &stats) != EVAL_CORPUS_OK)
        return EVAL_CORPUS_ERR_INVALID;
    if (stats.families != 0 || stats.cases != 0 || stats.sealed)
        return EVAL_CORPUS_ERR_INVALID;
    status = eval_cases_register(corpus);
    if (status != EVAL_CORPUS_OK) return status;
    status = eval_real_cases_register(corpus);
    if (status != EVAL_CORPUS_OK) return status;
    return eval_corpus_seal(corpus);
}

static const EvalRealCaseDescriptor* find_case(const char* id) {
    int i;
    if (!id) return NULL;
    for (i = 0; i < EVAL_REAL_CASES_TOTAL; i++) {
        if (strcmp(kCases[i].id, id) == 0) return &kCases[i];
    }
    return NULL;
}

int eval_real_cases_lookup(EvalCorpus* corpus, const char* id,
                           int purpose,
                           EvalRealCaseDescriptor* out) {
    const EvalRealCaseDescriptor* found;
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

int eval_real_cases_score_answer(EvalCorpus* corpus, const char* id,
                                 const char* answer) {
    EvalRealCaseDescriptor descriptor;
    int status = eval_real_cases_lookup(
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

int eval_real_cases_provenance_at(int index,
                                  EvalRealCaseProvenance* out) {
    const EvalRealCaseDescriptor* c;
    if (!out || index < 0 || index >= EVAL_REAL_CASES_TOTAL)
        return EVAL_CORPUS_ERR_INVALID;
    c = &kCases[index];
    out->id = c->id;
    out->family = c->family;
    out->split = c->split;
    out->source_author = c->source_author;
    out->source_title = c->source_title;
    out->source_year = c->source_year;
    out->public_domain_basis = c->public_domain_basis;
    out->adaptation = c->adaptation;
    return EVAL_CORPUS_OK;
}
