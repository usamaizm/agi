#include "knowledge.h"
#include "protocols.h"
#include "language.h"
#include "knowledge_graph.h"
#include "memory_safety.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <process.h>
#include <io.h>
#define knowledge_getpid _getpid
#else
#include <unistd.h>
#define knowledge_getpid getpid
#endif

#define KNOWLEDGE_FILE "knowledge.dat"
#define SPACED_REPETITION_BASE 2.0f
#define INFERENCE_THRESHOLD 0.7f

static int knowledge_fact_count_valid(const KnowledgeState* k) {
    return k && k->fact_count >= 0 && k->fact_count <= MAX_FACTS;
}

/* Save beside the destination so replacement stays on one filesystem
 * (the memory.c temp+rename+fsync pattern). */
static unsigned long knowledge_temp_counter;

static FILE* knowledge_open_temp(const char* path, char** temp_path) {
    size_t path_length = strlen(path);
    if (path_length > SIZE_MAX - 80) return NULL;

    size_t allocation = path_length + 80;
    char* candidate = (char*)malloc(allocation);
    if (!candidate) return NULL;

    for (unsigned int attempt = 0; attempt < 100; ++attempt) {
        unsigned long counter = ++knowledge_temp_counter;
        int written = snprintf(candidate, allocation, "%s.tmp.%ld.%lu",
                               path, (long)knowledge_getpid(), counter);
        if (written < 0 || (size_t)written >= allocation) break;

        FILE* file = fopen(candidate, "wbx");
        if (file) {
            *temp_path = candidate;
            return file;
        }
        if (errno != EEXIST) break;
    }

    free(candidate);
    return NULL;
}

static int knowledge_commit_temp(FILE* file, const char* temporary,
                                 const char* destination, int write_ok) {
    int ok = write_ok;
    if (ok && fflush(file) != 0) ok = 0;
#ifdef _WIN32
    if (ok && _commit(_fileno(file)) != 0) ok = 0;
#else
    if (ok && fsync(fileno(file)) != 0) ok = 0;
#endif
    if (fclose(file) != 0) ok = 0;

    if (ok) {
#ifdef _WIN32
        if (!MoveFileExA(temporary, destination,
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            ok = 0;
        }
#else
        if (rename(temporary, destination) != 0) ok = 0;
#endif
    }

    if (!ok) (void)remove(temporary);
    return ok ? 0 : -1;
}

int knowledge_save(KnowledgeState* k) {
    if (!k) return -1;
    if (k->fact_count < 0 || k->fact_count > MAX_FACTS) {
        /* A corrupt in-memory count must not destroy the good file on
         * disk: refuse the save and mark the store dirty so a caller
         * that reports persistence status can say so honestly. */
        k->save_dirty = 1;
        return -1;
    }

    char* temporary = NULL;
    FILE* f = knowledge_open_temp(KNOWLEDGE_FILE, &temporary);
    if (!f) {
        k->save_dirty = 1;
        return -1;
    }

    int ok = fprintf(f, "%d\n", k->fact_count) >= 0;
    for (int i = 0; ok && i < k->fact_count; ++i) {
        if (fprintf(f, "%s\n", k->facts[i]) < 0) ok = 0;
    }
    int result = knowledge_commit_temp(f, temporary, KNOWLEDGE_FILE, ok);
    free(temporary);
    /* The rename is atomic, so a failed save leaves the previous good
     * file on disk; the live facts stay in memory and the store is
     * dirty until the next successful save persists them. */
    k->save_dirty = (result == 0) ? 0 : 1;
    return result;
}

int knowledge_load_file(const char* path, KnowledgeState* k) {
    if (!path || !k) return -1;
    FILE* f = fopen(path, "r");
    if (!f) return -1;

    int declared_count = 0;
    if (fscanf(f, "%d", &declared_count) != 1 ||
        declared_count < 0 || declared_count > MAX_FACTS) {
        fclose(f);
        return -1;
    }

    /* Load into a local copy first: a malformed file must leave the
     * caller's live state untouched (the old code zeroed fact_count
     * on a bad header, dropping everything learned since startup). */
    int ch;
    while ((ch = fgetc(f)) != '\n' && ch != EOF) { }
    char facts[MAX_FACTS][MAX_FACT_LEN];
    int fact_count = 0;
    int result = 0;
    for (int i = 0; i < declared_count; ++i) {
        if (!fgets(facts[i], MAX_FACT_LEN, f)) {
            result = -1;
            break;
        }
        size_t length = strlen(facts[i]);
        if (length > 0 && facts[i][length - 1] == '\n') {
            facts[i][length - 1] = '\0';
        } else if (!feof(f)) {
            while ((ch = fgetc(f)) != '\n' && ch != EOF) { }
            result = -1;
            break;
        }
        ++fact_count;
    }
    if (fact_count != declared_count) result = -1;
    fclose(f);
    if (result != 0) return -1;
    /* Only the facts are replaced; patterns, associations,
     * categories and inferences stay live. */
    memcpy(k->facts, facts, sizeof(k->facts));
    k->fact_count = fact_count;
    return 0;
}

int knowledge_load(KnowledgeState* k) {
    if (!k) return -1;
    return knowledge_load_file(KNOWLEDGE_FILE, k);
}

int knowledge_load_merge(KnowledgeState* k) {
    /* Validate the live count before using it as an array bound. A
     * corrupted in-memory count must fail closed rather than letting
     * the duplicate scan read beyond facts[]. */
    if (!knowledge_fact_count_valid(k)) return -1;
    KnowledgeState candidate;
    memset(&candidate, 0, sizeof(candidate));
    if (knowledge_load_file(KNOWLEDGE_FILE, &candidate) != 0) {
        k->load_status = -1;
        return -1;
    }
    k->load_status = 0;
    int merged = 0;
    for (int i = 0; i < candidate.fact_count; ++i) {
        int present = 0;
        for (int j = 0; j < k->fact_count; ++j) {
            if (strcmp(k->facts[j], candidate.facts[i]) == 0) {
                present = 1;
                break;
            }
        }
        if (present || k->fact_count >= MAX_FACTS) continue;
        safe_strcpy(k->facts[k->fact_count], candidate.facts[i],
                    sizeof(k->facts[k->fact_count]));
        ++k->fact_count;
        ++merged;
    }
    return merged;
}

int knowledge_split_rule(const char* fact, char* condition, size_t condition_size,
                         char* result, size_t result_size) {
    if (!fact || !condition || !result || condition_size == 0 ||
        result_size == 0) return 0;
    const char* separator = strchr(fact, '=');
    if (!separator) return 0;
    size_t condition_length = (size_t)(separator - fact);
    if (condition_length >= condition_size) return 0;
    /* A result that does not fit must fail, not truncate into a
     * different rule that still reports success. */
    if (strlen(separator + 1) >= result_size) return 0;
    memcpy(condition, fact, condition_length);
    condition[condition_length] = '\0';
    safe_strcpy(result, separator + 1, result_size);

    char* start = condition;
    while (*start && isspace((unsigned char)*start)) ++start;
    if (start != condition) memmove(condition, start, strlen(start) + 1);
    size_t length = strlen(condition);
    while (length > 0 && isspace((unsigned char)condition[length - 1])) {
        condition[--length] = '\0';
    }

    start = result;
    while (*start && isspace((unsigned char)*start)) ++start;
    if (start != result) memmove(result, start, strlen(start) + 1);
    length = strlen(result);
    while (length > 0 && isspace((unsigned char)result[length - 1])) {
        result[--length] = '\0';
    }
    return condition[0] != '\0' && result[0] != '\0';
}

void knowledge_learn_pattern(KnowledgeState* k, const char* text) {
    if (!k || !text || k->pattern_count < 0 ||
        k->pattern_count > MAX_PATTERNS) return;

    char word[32] = {0};
    int wlen = 0;
    for (int i = 0; text[i]; i++) {
        if ((text[i] >= 'a' && text[i] <= 'z') ||
            (text[i] >= 'A' && text[i] <= 'Z')) {
            /* An over-long word must not truncate into a
             * collision with a different word's pattern. */
            if (wlen >= 31) return;
            word[wlen++] = (char)(text[i] >= 'A' && text[i] <= 'Z'
                                      ? text[i] + 32 : text[i]);
        }
    }
    if (wlen < 2) return;

    for (int i = 0; i < k->pattern_count; i++) {
        if (strcmp(k->patterns[i].pattern, word) == 0) {
            if (k->patterns[i].count < INT_MAX) k->patterns[i].count++;
            k->patterns[i].last_match = time(NULL);
            return;
        }
    }
    if (k->pattern_count >= MAX_PATTERNS) return;

    safe_strcpy(k->patterns[k->pattern_count].pattern, word,
                sizeof(k->patterns[k->pattern_count].pattern));
    k->patterns[k->pattern_count].count = 1;
    k->patterns[k->pattern_count].last_match = time(NULL);
    k->pattern_count++;
}

void knowledge_associate(KnowledgeState* k, const char* from, const char* to) {
    if (!k || !from || !to || !from[0] || !to[0] ||
        strlen(from) >= sizeof(k->associations[0].from) ||
        strlen(to) >= sizeof(k->associations[0].to) ||
        k->association_count < 0 ||
        k->association_count > MAX_ASSOCIATIONS) return;

    for (int i = 0; i < k->association_count; i++) {
        if (strcmp(k->associations[i].from, from) == 0 &&
            strcmp(k->associations[i].to, to) == 0) {
            k->associations[i].strength = 1.0f;
            if (k->associations[i].usage_count < INT_MAX)
                k->associations[i].usage_count++;
            return;
        }
    }

    if (k->association_count >= MAX_ASSOCIATIONS) return;

    safe_strcpy(k->associations[k->association_count].from, from,
                sizeof(k->associations[k->association_count].from));
    safe_strcpy(k->associations[k->association_count].to, to,
                sizeof(k->associations[k->association_count].to));
    k->associations[k->association_count].strength = 1.0f;
    k->associations[k->association_count].usage_count = 1;
    k->association_count++;
}

const char* knowledge_recall_associated(KnowledgeState* k, const char* key) {
    if (!k || !key || !key[0] || k->association_count < 0 ||
        k->association_count > MAX_ASSOCIATIONS) return NULL;

    static char result[64] = {0};
    float best_strength = 0.0f;
    result[0] = '\0';

    for (int i = 0; i < k->association_count; i++) {
        if (strstr(k->associations[i].from, key) || strcmp(k->associations[i].from, key) == 0) {
            if (k->associations[i].strength > best_strength) {
                best_strength = k->associations[i].strength;
                safe_strcpy(result, k->associations[i].to, sizeof(result));
            }
        }
    }

    return result[0] ? result : NULL;
}

void knowledge_strengthen_associations(KnowledgeState* k) {
    if (!k || k->association_count < 0 ||
        k->association_count > MAX_ASSOCIATIONS) return;

    for (int i = 0; i < k->association_count; i++) {
        if (k->associations[i].strength > 0.1f) {
            k->associations[i].strength *= 0.99f;
            if (k->associations[i].strength < 0.1f) {
                k->associations[i].strength = 0.1f;
            }
        }
    }
}

void knowledge_init(void* state) {
    if (!state) return;
    KnowledgeState* k = (KnowledgeState*)state;
    memset(k, 0, sizeof(*k));
    k->fact_count = 0;
    k->last_learned_count = 0;
    k->learning_rate = 1.0f;
    k->observation_count = 0;
    k->pattern_count = 0;
    k->association_count = 0;
    k->curiosity = 0.5f;
    k->last_learned_time = time(NULL);
    k->category_count = 0;
    k->inference_count = 0;
    k->meta_learning_rate = 0.5f;
    k->successful_inferences = 0;
    k->load_status = knowledge_load(k);
    if (k->fact_count == 0) {
        knowledge_add(k, "i_exist", -1);
        knowledge_add(k, "i_can_learn", -1);
        knowledge_add(k, "knowledge_is_power", -1);

        knowledge_add(k, "water_is_wet", -1);
        knowledge_add(k, "fire_is_hot", -1);
        knowledge_add(k, "cold_is_opposite_of_hot", -1);
        knowledge_add(k, "light_comes_from_sun", -1);
        knowledge_add(k, "darkness_comes_from_absence_of_light", -1);
        knowledge_add(k, "cause_leads_to_effect", -1);
        knowledge_add(k, "time_never_stops", -1);
        knowledge_add(k, "change_is_constant", -1);
    }
}

void knowledge_run(void* state) {
    if (!state) return;
    KnowledgeState* k = (KnowledgeState*)state;
    if (!knowledge_fact_count_valid(k)) return;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    if (k->fact_count > k->last_learned_count) {
        /* Bookkeeping only: new facts are not evidence of a good outcome,
           so no reward signal is synthesized here. */
        k->last_learned_count = k->fact_count;
        k->last_learned_time = time(NULL);
    }

    /* Owner ruling 2026-12-19: the periodic random dynamics are
     * removed. A tick invents no observation, decays no
     * association, runs no inference, and does not increment
     * curiosity; those change only through explicit calls with
     * real content (knowledge_add / knowledge_associate /
     * knowledge_infer). What remains is bookkeeping above and
     * learning patterns from the language module's actual
     * current tokens below. */

    LanguageState* lang = language_module_state();
    if (lang && lang->token_count > 0) {
        for (int i = 0; i < lang->token_count && i < 5; i++) {
            knowledge_learn_pattern(k, lang->tokens[i]);
        }
    }
}

void knowledge_cleanup(void* state) {
    KnowledgeState* k = (KnowledgeState*)state;
    if (k) {
        knowledge_save(k);
    }
}

/* Mirror a teach: fact into the canonical store (Milestone C, Stage D;
 * design §2.1; owner decision 2026-12-10: PROPOSED only, overriding
 * the design's ACCEPTED position): (condition, "taught", result),
 * TESTIMONIAL, SRC_USER_TEACH, source_id "teach", method "teach",
 * confidence 0.5, status PROPOSED. A taught fact is a claim, not
 * accepted evidence: the reasoning consult counts ACCEPTED assertions
 * only, so it cannot become a verified conclusion until promoted
 * (no promotion path is defined yet — see the summary). A failed
 * mirror is reported on stderr and never breaks the legacy add; an
 * identical non-retracted taught assertion already present means the
 * mirror is skipped, so a fact is never mirrored twice. */
static int knowledge_mirror_teach_fact(const char* fact) {
    char condition[128] = {0};
    char result[128] = {0};
    if (!knowledge_split_rule(fact, condition, sizeof(condition),
                              result, sizeof(result))) return 0;
    Assertion in;
    memset(&in, 0, sizeof(in));
    if (strlen(condition) >= sizeof(in.subject) ||
        strlen(result) >= sizeof(in.object)) return -1;
    Assertion existing[4];
    if (kg_assert_query_all(condition, "taught", result, -1,
                            existing, 4) > 0) return 0;
    safe_strcpy(in.subject, condition, sizeof(in.subject));
    safe_strcpy(in.predicate, "taught", sizeof(in.predicate));
    safe_strcpy(in.object, result, sizeof(in.object));
    in.category = ASSERT_TESTIMONIAL;
    in.source_type = SRC_USER_TEACH;
    safe_strcpy(in.source_id, "teach", sizeof(in.source_id));
    safe_strcpy(in.method, "teach", sizeof(in.method));
    in.episode_id = -1;
    in.confidence = 0.5f;
    in.status = ASSERT_PROPOSED;
    in.supersedes_id = -1;
    in.retracts_id = -1;
    if (kg_assert_add(&in) < 0) {
        fprintf(stderr, "[Knowledge] teach: canonical mirror failed for '%s'\n",
                fact);
        return -1;
    }
    return 1;
}

int knowledge_add(KnowledgeState* k, const char* fact, int source_module) {
    if (!k || !fact || !fact[0] || strlen(fact) >= MAX_FACT_LEN ||
        strchr(fact, '\n') || strchr(fact, '\r')) return -1;
    /* An empty, over-long, or newline-bearing fact cannot be
     * stored or persisted faithfully (knowledge.dat is one fact
     * per line); reject instead of truncating it into a
     * different fact. */
    if (!knowledge_fact_count_valid(k) || k->fact_count >= MAX_FACTS) return -1;

    if (knowledge_query(k, fact)) return 0;

    safe_strcpy(k->facts[k->fact_count], fact, sizeof(k->facts[k->fact_count]));
    k->fact_count++;

    int mirror_result = 1;
    if (source_module == KNOWLEDGE_SOURCE_TEACH) {
        mirror_result = knowledge_mirror_teach_fact(fact);
    }

    if (source_module >= 0 && k->observation_count >= 0 &&
        k->observation_count < MAX_KNOWLEDGE_OBSERVATIONS) {
        k->observations[k->observation_count++] = source_module;
    }

    if (k->fact_count % 10 == 0) {
        knowledge_save(k);
    }
    return mirror_result == 0 ? 1 : mirror_result;
}

/* Teach a "condition = result" rule through the public teach path and
 * persist it (teach/query validation slice). Returns a
 * KnowledgeTeachStatus: OK means the fact is stored in memory,
 * mirrored into the canonical store as PROPOSED, and saved to
 * knowledge.dat and knowledge_graph.dat. On SAVE_FAILED the fact
 * stays in memory and the legacy store is marked dirty (save_dirty)
 * when its save failed; the caller must report the failure instead
 * of confirming the rule. A duplicate changes nothing. The canonical
 * mirror is attempted (inside knowledge_add) before saving; a mirror
 * failure with successful saves still stores the legacy fact
 * (MIRROR_FAILED), and SAVE_FAILED takes precedence over
 * MIRROR_FAILED. No promotion happens here: the mirrored fact stays
 * PROPOSED. */
int knowledge_teach(KnowledgeState* k, const char* fact) {
    if (!k || !fact || strlen(fact) >= MAX_FACT_LEN ||
        !knowledge_fact_count_valid(k)) return KNOWLEDGE_TEACH_INVALID;
    char condition[128] = {0};
    char result[128] = {0};
    if (!knowledge_split_rule(fact, condition, sizeof(condition),
                              result, sizeof(result))) {
        return KNOWLEDGE_TEACH_INVALID;
    }
    /* The canonical assertion fields cap subject/object at 64 bytes; a
     * rule whose sides do not fit cannot be mirrored, so it is not
     * taught at all rather than half-taught. */
    if (strlen(condition) >= 64 || strlen(result) >= 64) {
        return KNOWLEDGE_TEACH_INVALID;
    }
    /* Pre-check fullness so STORE_FULL is distinguishable from a
     * mirror failure: knowledge_add returns -1 for both. After this
     * pre-check, on a validated rule, -1 from knowledge_add means
     * the canonical mirror failed (the legacy fact is still stored),
     * 0 means duplicate, and 1 means stored and mirrored. */
    if (k->fact_count >= MAX_FACTS) return KNOWLEDGE_TEACH_STORE_FULL;
    int added = knowledge_add(k, fact, KNOWLEDGE_SOURCE_TEACH);
    if (added == 0) return KNOWLEDGE_TEACH_DUPLICATE;
    /* Persist both stores the teach touches. A failure in either
     * leaves the fact in memory (dirty); the next successful save
     * persists it. The canonical save is attempted even when the
     * legacy save failed, so one store's failure does not lose the
     * other store's record. */
    int save_failed = 0;
    if (knowledge_save(k) != 0) save_failed = 1;
    if (kg_save("knowledge_graph.dat") != 0) save_failed = 1;
    if (save_failed) return KNOWLEDGE_TEACH_SAVE_FAILED;
    if (added == -1) return KNOWLEDGE_TEACH_MIRROR_FAILED;
    return KNOWLEDGE_TEACH_OK;
}

bool knowledge_query(KnowledgeState* k, const char* fact) {
    if (!knowledge_fact_count_valid(k) || !fact) return false;
    for (int i = 0; i < k->fact_count; i++) {
        if (strstr(k->facts[i], fact)) return true;
    }
    return false;
}

int knowledge_count(KnowledgeState* k) {
    return knowledge_fact_count_valid(k) ? k->fact_count : 0;
}

float knowledge_get_progress(KnowledgeState* k) {
    if (!knowledge_fact_count_valid(k)) return 0.0f;
    return (float)k->fact_count / (float)MAX_FACTS;
}

void knowledge_observe(KnowledgeState* k, int module_id) {
    /* Owner ruling 2026-12-19: random knowledge dynamics are
     * removed. This used to invent a randomly chosen canned
     * "observation" fact; a module id alone carries no observed
     * content, so nothing is recorded here. Real observations
     * enter through knowledge_add with their actual content. */
    (void)k;
    (void)module_id;
}

void knowledge_categorize(KnowledgeState* k, const char* fact, const char* category) {
    if (!knowledge_fact_count_valid(k) || !fact || !category ||
        !fact[0] || !category[0] ||
        strlen(category) >= sizeof(k->categories[0].category) ||
        k->category_count < 0 || k->category_count > MAX_CATEGORIES) return;

    int cat_idx = -1;
    for (int i = 0; i < k->category_count; i++) {
        if (strcmp(k->categories[i].category, category) == 0) {
            cat_idx = i;
            break;
        }
    }

    if (cat_idx == -1 && k->category_count < MAX_CATEGORIES) {
        cat_idx = k->category_count;
        safe_strcpy(k->categories[cat_idx].category, category,
                    sizeof(k->categories[cat_idx].category));
        k->categories[cat_idx].count = 0;
        k->category_count++;
    }

    if (cat_idx >= 0) {
        if (k->categories[cat_idx].count < 0 ||
            k->categories[cat_idx].count > 32) return;
        int fact_idx = -1;
        for (int i = 0; i < k->fact_count; i++) {
            if (strcmp(k->facts[i], fact) == 0) {
                fact_idx = i;
                break;
            }
        }

        if (fact_idx >= 0 && k->categories[cat_idx].count < 32) {
            for (int i = 0; i < k->categories[cat_idx].count; i++) {
                if (k->categories[cat_idx].fact_indices[i] == fact_idx) return;
            }
            k->categories[cat_idx].fact_indices[k->categories[cat_idx].count++] = fact_idx;
        }
    }
}

const char* knowledge_recall_category(KnowledgeState* k, const char* category) {
    if (!k || !category || !category[0] ||
        !knowledge_fact_count_valid(k) || k->category_count < 0 ||
        k->category_count > MAX_CATEGORIES) return NULL;

    static char result[MAX_FACT_LEN];
    result[0] = '\0';
    for (int i = 0; i < k->category_count; i++) {
        if (strcmp(k->categories[i].category, category) != 0) continue;
        int count = k->categories[i].count;
        if (count < 0 || count > 32) return NULL;
        /* Deterministic: the first categorized fact, in the
         * order it was categorized. The former random pick was
         * part of the removed random dynamics (2026-12-19). */
        for (int j = 0; j < count; j++) {
            int fact_idx = k->categories[i].fact_indices[j];
            if (fact_idx >= 0 && fact_idx < k->fact_count) {
                safe_strcpy(result, k->facts[fact_idx], sizeof(result));
                return result;
            }
        }
        return NULL;
    }
    return NULL;
}

int knowledge_infer(KnowledgeState* k) {
    if (!k || k->association_count < 2 ||
        k->association_count > MAX_ASSOCIATIONS ||
        k->inference_count < 0 ||
        k->inference_count > MAX_INFERENCES) return 0;

    int new_inferences = 0;

    for (int i = 0; i < k->association_count; i++) {
        for (int j = 0; j < k->association_count; j++) {
            if (i == j) continue;
            if (strcmp(k->associations[i].to, k->associations[j].from) == 0) {
                if (k->associations[i].strength > INFERENCE_THRESHOLD &&
                    k->associations[j].strength > INFERENCE_THRESHOLD) {

                    int inferred = 0;
                    for (int m = 0; m < k->inference_count; m++) {
                        if (strcmp(k->inferences[m].from, k->associations[i].from) == 0 &&
                            strcmp(k->inferences[m].to, k->associations[j].to) == 0) {
                            inferred = 1;
                            break;
                        }
                    }

                    if (!inferred && k->inference_count < MAX_INFERENCES) {
                        strncpy(k->inferences[k->inference_count].from, k->associations[i].from, 63);
                        k->inferences[k->inference_count].from[63] = '\0';
                        strncpy(k->inferences[k->inference_count].to, k->associations[j].to, 63);
                        k->inferences[k->inference_count].to[63] = '\0';
                        strncpy(k->inferences[k->inference_count].via, k->associations[i].to, 63);
                        k->inferences[k->inference_count].via[63] = '\0';
                        k->inferences[k->inference_count].used = 0;
                        k->inference_count++;
                        new_inferences++;
                    }
                }
            }
        }
    }

    if (new_inferences > 0) {
        if (k->successful_inferences <= INT_MAX - new_inferences)
            k->successful_inferences += new_inferences;
        if (isfinite(k->meta_learning_rate))
            k->meta_learning_rate += 0.01f * (float)new_inferences;
    }

    return new_inferences;
}


/* Tranche 2 command helpers: padded fixed-size strings must be
 * NUL-terminated with zero padding (goal-handler precedent), and
 * replies ride MSG_RESPONSE echoing the correlation id. */
static int cmd_str_valid(const char* s, size_t cap, int allow_empty) {
    const char* end = (const char*)memchr(s, 0, cap);
    if (!end || (!allow_empty && end == s)) return 0;
    for (const char* p = end + 1; p < s + cap; ++p)
        if (*p != 0) return 0;
    return 1;
}

static void knowledge_cmd_reply(const Message* msg,
                                const KnowledgeCommandReplyMsg* reply) {
    if (msg->from_port >= 0) {
        int self = port_find(get_port_manager(), "knowledge");
        proto_respond(self, msg, reply, sizeof(*reply));
    }
}

static int knowledge_handle_command(const Message* msg) {
    if (msg->is_remote || msg->size != sizeof(KnowledgeCommandMsg))
        return -1;
    KnowledgeCommandMsg cmd;
    memcpy(&cmd, msg->data, sizeof(cmd));
    if (!cmd_str_valid(cmd.fact, sizeof(cmd.fact), 0)) return -1;
    KnowledgeState* k = knowledge_module_state();
    KnowledgeCommandReplyMsg reply;
    memset(&reply, 0, sizeof(reply));
    reply.command = cmd.command;
    if (cmd.command == KNOWLEDGE_COMMAND_TEACH) {
        int status = knowledge_teach(k, cmd.fact);
        reply.result = status;
        reply.value = knowledge_count(k);
        knowledge_cmd_reply(msg, &reply);
        return (status == KNOWLEDGE_TEACH_OK ||
                status == KNOWLEDGE_TEACH_DUPLICATE) ? 0 : -1;
    }
    if (cmd.command == KNOWLEDGE_COMMAND_QUERY) {
        int found = knowledge_query(k, cmd.fact) ? 1 : 0;
        reply.result = found;
        reply.value = knowledge_count(k);
        knowledge_cmd_reply(msg, &reply);
        return found ? 0 : -1;
    }
    return -1;
}

int knowledge_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return knowledge_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(KnowledgeReportMsg)) {
        return -1;
    }
    KnowledgeReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    const KnowledgeState* k = knowledge_module_state();
    if (!knowledge_fact_count_valid(k) ||
        k->last_learned_count < 0 ||
        k->last_learned_count > MAX_FACTS ||
        k->observation_count < 0 ||
        k->observation_count > MAX_KNOWLEDGE_OBSERVATIONS ||
        k->pattern_count < 0 || k->pattern_count > MAX_PATTERNS ||
        k->association_count < 0 ||
        k->association_count > MAX_ASSOCIATIONS ||
        k->category_count < 0 || k->category_count > MAX_CATEGORIES ||
        k->inference_count < 0 || k->inference_count > MAX_INFERENCES ||
        k->successful_inferences < 0 ||
        (k->save_dirty != 0 && k->save_dirty != 1)) {
        return -1;
    }
    if (payload.fact_count != (int64_t)k->fact_count ||
        payload.last_learned_count != (int64_t)k->last_learned_count ||
        payload.observation_count != (int64_t)k->observation_count ||
        payload.pattern_count != (int64_t)k->pattern_count ||
        payload.association_count != (int64_t)k->association_count ||
        payload.category_count != (int64_t)k->category_count ||
        payload.inference_count != (int64_t)k->inference_count ||
        payload.successful_inferences !=
            (int64_t)k->successful_inferences ||
        payload.save_dirty != (int64_t)k->save_dirty ||
        payload.curiosity != k->curiosity ||
        payload.learning_rate != k->learning_rate ||
        payload.meta_learning_rate != k->meta_learning_rate) {
        return -1;
    }
    return 0;
}

static KnowledgeState state = {0};

KnowledgeState* knowledge_module_state(void) {
    return &state;
}

Module* knowledge_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "knowledge", &state, knowledge_init, knowledge_run, knowledge_cleanup);
    }
    return &m;
}
