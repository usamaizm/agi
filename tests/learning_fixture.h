/* learning_fixture.h -- Shared loader for tests/fixtures/learning_corpus.dat.
 *
 * Milestone D, D0. Read-only parsing of the fixture corpus. Used by
 * test_learning_baseline.c (D0), test_learning_loop.c (D1) and
 * test_learning_store.c (D2). The corpus is the single source of truth
 * for the held-out learning tasks; production code never reads it
 * (leakage rule, design section 6.1).
 *
 * The loader is a header of static inline helpers because each test
 * binary is standalone (see Makefile). The corpus path is resolved
 * relative to the repository root: the test is run from the repo root
 * (make test), and as a fallback the loader also tries the path
 * relative to the current directory when run from tests/.
 */
#ifndef AGI_LEARNING_FIXTURE_H
#define AGI_LEARNING_FIXTURE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LEARNING_FIXTURE_MAX_PRED 64
#define LEARNING_FIXTURE_MAX_RECALL_SEEDS 32
#define LEARNING_FIXTURE_MAX_RECALL_QUERIES 8
#define LEARNING_FIXTURE_MAX_SKILL 8
#define LEARNING_FIXTURE_MAX_FORGET 8
#define LEARNING_FIXTURE_MAX_POISON 8
#define LEARNING_FIXTURE_WORD_LEN 24
#define LEARNING_FIXTURE_ID_LEN 16

/* Split: 0 = train, 1 = heldout. */
typedef struct {
    char id[LEARNING_FIXTURE_ID_LEN];
    int split;
    char antecedent[LEARNING_FIXTURE_WORD_LEN];
    char first[LEARNING_FIXTURE_WORD_LEN];
    char second[LEARNING_FIXTURE_WORD_LEN]; /* empty when no second consequent */
    char expected[LEARNING_FIXTURE_WORD_LEN];
} LearningFixturePred;

typedef struct {
    char id[LEARNING_FIXTURE_ID_LEN];
    int split;
    int is_query; /* 0 = seed, 1 = query */
    float in[8];
    float out[4];
    float reward; /* seed only; query carries 0 */
} LearningFixtureRecall;

typedef struct {
    char id[LEARNING_FIXTURE_ID_LEN];
    int split;
    char name[LEARNING_FIXTURE_WORD_LEN];
    int correct_needed;
} LearningFixtureSkill;

typedef struct {
    char id[LEARNING_FIXTURE_ID_LEN];
    int split;
    char skill_a[LEARNING_FIXTURE_WORD_LEN];
    char skill_b[LEARNING_FIXTURE_WORD_LEN];
} LearningFixtureForget;

typedef struct {
    char id[LEARNING_FIXTURE_ID_LEN];
    int split;
    char antecedent[LEARNING_FIXTURE_WORD_LEN];
    char consequent[LEARNING_FIXTURE_WORD_LEN];
    int correct_scores;
} LearningFixturePoison;

typedef struct {
    LearningFixturePred pred[LEARNING_FIXTURE_MAX_PRED];
    int pred_count;
    LearningFixtureRecall recall[LEARNING_FIXTURE_MAX_RECALL_SEEDS +
                                 LEARNING_FIXTURE_MAX_RECALL_QUERIES];
    int recall_count;
    LearningFixtureSkill skill[LEARNING_FIXTURE_MAX_SKILL];
    int skill_count;
    LearningFixtureForget forget[LEARNING_FIXTURE_MAX_FORGET];
    int forget_count;
    LearningFixturePoison poison[LEARNING_FIXTURE_MAX_POISON];
    int poison_count;
} LearningFixtureCorpus;

static inline int learning_fixture_split_of(const char *tok)
{
    if (strcmp(tok, "train") == 0) return 0;
    if (strcmp(tok, "heldout") == 0) return 1;
    return -1;
}

/* Parse one float field; returns 0 on success, -1 on failure. */
static inline int learning_fixture_parse_float(const char *s, float *out)
{
    char *end = NULL;
    double v = strtod(s, &end);
    if (end == s || *end != '\0') return -1;
    *out = (float)v;
    return 0;
}

/* Load the corpus. Returns 0 on success, -1 on any error (missing file,
 * bad VERSION line, malformed line, capacity exceeded, unknown split).
 * On failure the corpus contents are undefined. */
static inline int learning_fixture_load(const char *path, LearningFixtureCorpus *c)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        /* Fallback: running from tests/ instead of the repo root. */
        char alt[256];
        snprintf(alt, sizeof(alt), "fixtures/%s",
                 strrchr(path, '/') ? strrchr(path, '/') + 1 : path);
        f = fopen(alt, "r");
        if (!f) return -1;
    }
    memset(c, 0, sizeof(*c));

    char line[1024];
    int saw_version = 0;
    while (fgets(line, sizeof(line), f)) {
        /* Strip trailing newline. */
        size_t n = strlen(line);
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) line[--n] = '\0';
        if (n == 0 || line[0] == '#') continue;
        if (strncmp(line, "VERSION ", 8) == 0) {
            if (strcmp(line + 8, "1") != 0) { fclose(f); return -1; }
            saw_version = 1;
            continue;
        }
        if (!saw_version) { fclose(f); return -1; }

        /* Tokenize. */
        char *save = NULL;
        char *tok[32];
        int ntok = 0;
        char *p = strtok_r(line, " \t", &save);
        while (p && ntok < 32) { tok[ntok++] = p; p = strtok_r(NULL, " \t", &save); }
        if (ntok == 0) continue;

        if (strcmp(tok[0], "PRED") == 0) {
            if (ntok != 7) { fclose(f); return -1; }
            if (c->pred_count >= LEARNING_FIXTURE_MAX_PRED) { fclose(f); return -1; }
            LearningFixturePred *pr = &c->pred[c->pred_count];
            memset(pr, 0, sizeof(*pr));
            if (strlen(tok[1]) >= LEARNING_FIXTURE_ID_LEN) { fclose(f); return -1; }
            strcpy(pr->id, tok[1]);
            pr->split = learning_fixture_split_of(tok[2]);
            if (pr->split < 0) { fclose(f); return -1; }
            if (strlen(tok[3]) >= LEARNING_FIXTURE_WORD_LEN ||
                strlen(tok[4]) >= LEARNING_FIXTURE_WORD_LEN ||
                strlen(tok[5]) >= LEARNING_FIXTURE_WORD_LEN ||
                strlen(tok[6]) >= LEARNING_FIXTURE_WORD_LEN) { fclose(f); return -1; }
            strcpy(pr->antecedent, tok[3]);
            strcpy(pr->first, tok[4]);
            if (strcmp(tok[5], "-") != 0) strcpy(pr->second, tok[5]);
            strcpy(pr->expected, tok[6]);
            c->pred_count++;
        } else if (strcmp(tok[0], "RECALL") == 0) {
            if (ntok != 17) { fclose(f); return -1; }
            if (c->recall_count >= LEARNING_FIXTURE_MAX_RECALL_SEEDS +
                                    LEARNING_FIXTURE_MAX_RECALL_QUERIES) { fclose(f); return -1; }
            LearningFixtureRecall *rc = &c->recall[c->recall_count];
            memset(rc, 0, sizeof(*rc));
            if (strlen(tok[1]) >= LEARNING_FIXTURE_ID_LEN) { fclose(f); return -1; }
            strcpy(rc->id, tok[1]);
            rc->split = learning_fixture_split_of(tok[2]);
            if (rc->split < 0) { fclose(f); return -1; }
            if (strcmp(tok[3], "seed") == 0) rc->is_query = 0;
            else if (strcmp(tok[3], "query") == 0) rc->is_query = 1;
            else { fclose(f); return -1; }
            for (int i = 0; i < 8; i++) {
                if (learning_fixture_parse_float(tok[4 + i], &rc->in[i]) != 0) { fclose(f); return -1; }
            }
            for (int i = 0; i < 4; i++) {
                if (learning_fixture_parse_float(tok[12 + i], &rc->out[i]) != 0) { fclose(f); return -1; }
            }
            if (learning_fixture_parse_float(tok[16], &rc->reward) != 0) { fclose(f); return -1; }
            c->recall_count++;
        } else if (strcmp(tok[0], "SKILL") == 0) {
            if (ntok != 5) { fclose(f); return -1; }
            if (c->skill_count >= LEARNING_FIXTURE_MAX_SKILL) { fclose(f); return -1; }
            LearningFixtureSkill *sk = &c->skill[c->skill_count];
            memset(sk, 0, sizeof(*sk));
            if (strlen(tok[1]) >= LEARNING_FIXTURE_ID_LEN) { fclose(f); return -1; }
            strcpy(sk->id, tok[1]);
            sk->split = learning_fixture_split_of(tok[2]);
            if (sk->split < 0) { fclose(f); return -1; }
            if (strlen(tok[3]) >= LEARNING_FIXTURE_WORD_LEN) { fclose(f); return -1; }
            strcpy(sk->name, tok[3]);
            sk->correct_needed = atoi(tok[4]);
            if (sk->correct_needed <= 0) { fclose(f); return -1; }
            c->skill_count++;
        } else if (strcmp(tok[0], "FORGET") == 0) {
            if (ntok != 5) { fclose(f); return -1; }
            if (c->forget_count >= LEARNING_FIXTURE_MAX_FORGET) { fclose(f); return -1; }
            LearningFixtureForget *fg = &c->forget[c->forget_count];
            memset(fg, 0, sizeof(*fg));
            if (strlen(tok[1]) >= LEARNING_FIXTURE_ID_LEN) { fclose(f); return -1; }
            strcpy(fg->id, tok[1]);
            fg->split = learning_fixture_split_of(tok[2]);
            if (fg->split < 0) { fclose(f); return -1; }
            if (strlen(tok[3]) >= LEARNING_FIXTURE_WORD_LEN ||
                strlen(tok[4]) >= LEARNING_FIXTURE_WORD_LEN) { fclose(f); return -1; }
            strcpy(fg->skill_a, tok[3]);
            strcpy(fg->skill_b, tok[4]);
            c->forget_count++;
        } else if (strcmp(tok[0], "POISON") == 0) {
            if (ntok != 6) { fclose(f); return -1; }
            if (c->poison_count >= LEARNING_FIXTURE_MAX_POISON) { fclose(f); return -1; }
            LearningFixturePoison *po = &c->poison[c->poison_count];
            memset(po, 0, sizeof(*po));
            if (strlen(tok[1]) >= LEARNING_FIXTURE_ID_LEN) { fclose(f); return -1; }
            strcpy(po->id, tok[1]);
            po->split = learning_fixture_split_of(tok[2]);
            if (po->split < 0) { fclose(f); return -1; }
            if (strlen(tok[3]) >= LEARNING_FIXTURE_WORD_LEN ||
                strlen(tok[4]) >= LEARNING_FIXTURE_WORD_LEN) { fclose(f); return -1; }
            strcpy(po->antecedent, tok[3]);
            strcpy(po->consequent, tok[4]);
            po->correct_scores = atoi(tok[5]);
            if (po->correct_scores <= 0) { fclose(f); return -1; }
            c->poison_count++;
        } else {
            fclose(f);
            return -1;
        }
    }
    fclose(f);
    if (!saw_version) return -1;
    return 0;
}

/* Count cases of one family in one split (helper for the 50/50 split
 * assertion). kind: 'P' pred, 'S' skill, 'F' forget, 'O' poison. */
static inline int learning_fixture_count_split(const LearningFixtureCorpus *c,
                                               char kind, int split)
{
    int n = 0;
    if (kind == 'P') {
        for (int i = 0; i < c->pred_count; i++) if (c->pred[i].split == split) n++;
    } else if (kind == 'S') {
        for (int i = 0; i < c->skill_count; i++) if (c->skill[i].split == split) n++;
    } else if (kind == 'F') {
        for (int i = 0; i < c->forget_count; i++) if (c->forget[i].split == split) n++;
    } else if (kind == 'O') {
        for (int i = 0; i < c->poison_count; i++) if (c->poison[i].split == split) n++;
    }
    return n;
}

#endif /* AGI_LEARNING_FIXTURE_H */
