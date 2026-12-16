/* Teach/query validation slice: public-interface teach -> candidate
 * recall -> ACCEPTED-only filtering -> contradiction -> retraction ->
 * restart -> surfaced persistence failure (design
 * teach-query-validation-slice-design.md §1-§3).
 *
 * Runs from the repository root; the knowledge.dat /
 * knowledge_graph.dat / ltm.dat files it writes are removed at the end.
 * Links knowledge.c, knowledge_graph.c (full build, so the retraction
 * hook fires), language.c, reasoning.c, memory.c, long_term_memory.c
 * and resource.c. Stubs follow the tests/test_migration.c pattern (the
 * test never calls the stubbed paths). The event-bus publish path and
 * the language module's provider/semantic/speech dependencies are
 * stubbed here; the stubs are checked against the real headers by the
 * compiler, the same pattern tests/test_state_manager.c uses.
 *
 * Contract under test (dirty, not rollback — see
 * docs/PERSISTENCE.md): knowledge_teach stores the fact, mirrors it
 * as PROPOSED, and saves both stores. On a failed save the fact stays
 * in memory, the store is marked dirty (save_dirty), and the caller
 * reports the failure; the next successful save persists the dirty
 * fact. No promotion happens here: a PROPOSED taught fact is a
 * candidate, never verified evidence. The retrieval rain pair is out
 * of scope (separate redesign lane).
 */
#include "knowledge.h"
#include "knowledge_graph.h"
#include "language.h"
#include "reasoning.h"
#include "memory.h"
#include "long_term_memory.h"
#include "resource.h"
#include "event_bus.h"
#include "io.h"
#include "model_provider.h"
#include "semantic.h"
#include "semantics.h"
#include "speech.h"
#include "semantic_web.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#define test_mkdir(path) _mkdir(path)
#define test_rmdir(path) _rmdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define test_mkdir(path) mkdir(path, 0700)
#define test_rmdir(path) rmdir(path)
#endif

/* Stubs for symbols language.c / knowledge_graph.c reference but
 * this test never calls. */
EventBusState* event_bus_module_state(void) { return NULL; }
int event_bus_publish(EventBusState* bus, EventBusType type, const char* source,
                      const char* payload) {
    (void)bus; (void)type; (void)source; (void)payload;
    return -1;
}
IOState* io_module_state(void) { return NULL; }
void io_write(IOState* io, const char* msg) { (void)io; (void)msg; }
int agi_model_generate(const char* context, const char* input, char* output,
                       size_t output_size) {
    (void)context; (void)input; (void)output; (void)output_size;
    return 0;
}
agi_status semantic_web_init(void) { return AGI_OK; }
agi_status semantic_web_save(void) { return AGI_OK; }
void semantic_web_learn_from_input(const char* input) { (void)input; }
int semantic_web_generate(const char* input, char* output, int output_size) {
    (void)input; (void)output; (void)output_size;
    return 0;
}
int semantic_web_node_count(void) { return 0; }
const web_node* semantic_web_node(int idx) { (void)idx; return NULL; }
void semantic_init(void) { }
void semantic_analyze(const char* input, semantic_analysis* out) {
    (void)input; (void)out;
}
void semantic_feed_web(const semantic_analysis* analysis) { (void)analysis; }
void semantics_init(void) { }
void semantics_resolve_context(semantic_analysis* analysis) { (void)analysis; }
void semantics_process(const semantic_analysis* analysis, char* meaning,
                       int meaning_size) {
    (void)analysis; (void)meaning; (void)meaning_size;
}
void speech_say_text(const char* text) { (void)text; }

static void write_text(const char* path, const char* text) {
    FILE* file = fopen(path, "w");
    assert(file != NULL);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
}

static int read_file_bytes(const char* path, char* buf, size_t size) {
    FILE* file = fopen(path, "r");
    if (!file || size == 0) return -1;
    size_t n = fread(buf, 1, size - 1, file);
    buf[n] = '\0';
    fclose(file);
    return (int)n;
}

static int file_exists(const char* path) {
    FILE* file = fopen(path, "r");
    if (!file) return 0;
    fclose(file);
    return 1;
}

static int taught_count(const char* subject, const char* object, int status_filter) {
    Assertion found[8];
    return kg_assert_query_all(subject, "taught", object, status_filter, found, 8);
}

int main(void) {
    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    remove("ltm.dat");
    assert(kg_init() == 0);
    KnowledgeState* k = knowledge_module_state();
    assert(k != NULL);

    /* --- boot-load ordering: knowledge before LTM; merge never drops
     * live state (design §3). This is the order the runtime expects:
     * knowledge_init loads knowledge.dat at startup, LTM initializes
     * later through state_manager_load, and a reload merges. --- */
    write_text("knowledge.dat", "1\ndisk fact\n");
    memset(k, 0, sizeof(*k));
    knowledge_init(k);
    assert(k->fact_count == 1);
    assert(knowledge_query(k, "disk fact"));
    assert(knowledge_add(k, "live fact", -1) == 1);
    assert(k->fact_count == 2);
    assert(ltm_init() == AGI_OK);
    assert(ltm_count() == 0);
    write_text("knowledge.dat", "2\ndisk fact\nsecond disk fact\n");
    assert(knowledge_load_merge(k) == 1);
    assert(k->fact_count == 3);
    assert(knowledge_query(k, "disk fact"));
    assert(knowledge_query(k, "live fact"));
    assert(knowledge_query(k, "second disk fact"));

    /* Reset for the teach sections: fresh stores, no files. */
    kg_cleanup();
    memset(k, 0, sizeof(*k));
    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    remove("ltm.dat");

    /* --- teach: status codes, canonical mirror, duplicates, invalid
     * input (design §1 step 1, §2). --- */
    assert(knowledge_teach(k, "sky = blue") == KNOWLEDGE_TEACH_OK);
    assert(k->fact_count == 1);
    assert(knowledge_query(k, "sky = blue"));
    assert(k->save_dirty == 0);
    Assertion found[8];
    assert(taught_count("sky", "blue", ASSERT_PROPOSED) == 1);
    assert(kg_assert_query_all("sky", "taught", "blue", ASSERT_PROPOSED,
                               found, 8) == 1);
    assert(found[0].category == ASSERT_TESTIMONIAL);
    assert(found[0].source_type == SRC_USER_TEACH);
    assert(strcmp(found[0].source_id, "teach") == 0);
    assert(strcmp(found[0].method, "teach") == 0);
    assert(found[0].confidence == 0.5f);
    assert(found[0].status == ASSERT_PROPOSED);
    assert(file_exists("knowledge.dat"));
    assert(file_exists("knowledge_graph.dat"));

    /* A duplicate changes nothing: no second fact, no second mirror. */
    assert(knowledge_teach(k, "sky = blue") == KNOWLEDGE_TEACH_DUPLICATE);
    assert(k->fact_count == 1);
    assert(taught_count("sky", "blue", ASSERT_PROPOSED) == 1);

    /* Invalid rules are refused, not half-taught. */
    assert(knowledge_teach(k, "no equals here") == KNOWLEDGE_TEACH_INVALID);
    assert(knowledge_teach(k, "sky =") == KNOWLEDGE_TEACH_INVALID);
    assert(knowledge_teach(k, "= blue") == KNOWLEDGE_TEACH_INVALID);
    assert(knowledge_teach(k, "") == KNOWLEDGE_TEACH_INVALID);
    assert(knowledge_teach(NULL, "sky = blue") == KNOWLEDGE_TEACH_INVALID);
    assert(knowledge_teach(k, NULL) == KNOWLEDGE_TEACH_INVALID);
    char long_condition[80];
    memset(long_condition, 'a', 70);
    long_condition[70] = '\0';
    char long_rule[128];
    snprintf(long_rule, sizeof(long_rule), "%s = y", long_condition);
    assert(knowledge_teach(k, long_rule) == KNOWLEDGE_TEACH_INVALID);
    assert(k->fact_count == 1);

    /* A full store refuses the teach. */
    int saved_count = k->fact_count;
    k->fact_count = MAX_FACTS;
    assert(knowledge_teach(k, "full = test") == KNOWLEDGE_TEACH_STORE_FULL);
    k->fact_count = saved_count;

    /* knowledge_add reports main's semantics (documented in
     * knowledge.h): 1 stored, 0 duplicate, -1 bad input / full /
     * mirror failed. */
    assert(knowledge_add(k, "plain fact", -1) == 1);
    assert(knowledge_add(k, "plain fact", -1) == 0);
    assert(knowledge_add(NULL, "x", -1) == -1);
    assert(k->fact_count == 2);

    /* Direct knowledge_add teach-source quirks that knowledge_teach
     * validation exists to prevent: a fact that does not split is
     * stored legacy-only and reported as stored (1) with the mirror
     * silently skipped, while an overlong rule stores the legacy
     * fact but reports -1 (mirror failed). Neither has a canonical
     * candidate. */
    assert(knowledge_add(k, "no equals", KNOWLEDGE_SOURCE_TEACH) == 1);
    assert(knowledge_query(k, "no equals"));
    assert(taught_count("no equals", NULL, -1) == 0);
    assert(knowledge_add(k, long_rule, KNOWLEDGE_SOURCE_TEACH) == -1);
    assert(knowledge_query(k, long_rule));
    assert(taught_count(long_condition, "y", -1) == 0);
    assert(k->fact_count == 4);

    /* --- candidate recall through the production read path
     * (design §1 step 2). --- */
    char output[256] = {0};
    assert(language_taught_rule_lookup("sky", output, sizeof(output)) == 1);
    assert(strcmp(output, "blue") == 0);
    assert(language_taught_rule_lookup("nothing matches", output,
                                       sizeof(output)) == 0);

    /* --- ACCEPTED-only filtering: a PROPOSED taught fact is a
     * candidate, never verified evidence (design §1 step 3). --- */
    ReasoningState r;
    reasoning_init(&r);
    ReasoningAnswer ans;
    assert(reasoning_consult_query(&r, "sky", "taught", "blue", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.support == 0.0f);
    assert(ans.contradiction == 0.0f);
    assert(ans.premise_count == 0);
    assert(ans.conclusion_index == -1);

    /* --- contradiction: a disputed pair, contract A (design §1
     * step 4). --- */
    assert(knowledge_teach(k, "iron = magnetic") == KNOWLEDGE_TEACH_OK);
    assert(taught_count("iron", "magnetic", ASSERT_PROPOSED) == 1);
    Assertion neg;
    memset(&neg, 0, sizeof(neg));
    strcpy(neg.subject, "iron");
    strcpy(neg.predicate, "NOT taught");
    strcpy(neg.object, "magnetic");
    neg.category = ASSERT_TESTIMONIAL;
    neg.source_type = SRC_USER_TEACH;
    strcpy(neg.source_id, "teach");
    strcpy(neg.method, "teach");
    neg.episode_id = -1;
    neg.confidence = 0.9f;
    neg.status = ASSERT_PROPOSED;
    neg.supersedes_id = -1;
    neg.retracts_id = -1;
    int64_t neg_id = kg_assert_add(&neg);
    assert(neg_id > 0);
    /* Both twins are DISPUTED now (add-time polarity detection); the
     * dispute is recorded once, as a polarity conflict. */
    assert(kg_assert_query_all("iron", "taught", "magnetic", ASSERT_DISPUTED,
                               found, 8) == 1);
    uint64_t iron_id = found[0].id;
    Assertion got;
    assert(kg_assert_get(iron_id, &got) == 0);
    assert(got.status == ASSERT_DISPUTED);
    assert(kg_assert_get((uint64_t)neg_id, &got) == 0);
    assert(got.status == ASSERT_DISPUTED);
    assert(kg_dispute_count() == 1);
    Dispute dispute;
    assert(kg_dispute_get(0, &dispute) == 0);
    assert(dispute.conflict_class == DISPUTE_POLARITY);
    /* The consult counts ACCEPTED only for support (0.0) and takes the
     * strongest record per source for contradiction: both twins share
     * (SRC_USER_TEACH, "teach"), so the 0.9 negated twin wins over the
     * 0.5 mirror — 0.9, not 0.1 (AiChat 0011, settled from
     * reasoning.c's best-per-source rule). Nothing is verified. */
    assert(reasoning_consult_query(&r, "iron", "taught", "magnetic", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.conclusion_index == -1);
    assert(ans.support == 0.0f);
    assert(fabsf(ans.contradiction - 0.9f) < 0.0001f);
    assert(ans.premise_count == 0);

    /* --- retraction: the hook fires, the legacy rule is suppressed
     * (design §1 step 5). --- */
    assert(kg_assert_query_all("sky", "taught", "blue", ASSERT_PROPOSED,
                               found, 8) == 1);
    uint64_t sky_id = found[0].id;
    MemoryState* mem = memory_module_state();
    memory_init(mem);
    assert(memory_store(mem, "plain record", MEMORY_STM, 0.5f));
    assert(memory_store_with_assertion(mem, "cites sky rule", MEMORY_STM, 0.9f,
                                      (int64_t)sky_id));
    assert(mem->stm_count == 2);
    kg_set_retraction_hook(memory_retraction_forget);
    assert(kg_assert_retract(sky_id, "test retraction") == 0);
    assert(taught_count("sky", "blue", ASSERT_RETRACTED) == 1);
    assert(memory_retrieve(mem, "cites sky rule") == NULL);
    assert(memory_retrieve(mem, "plain record") != NULL);
    /* A RETRACTED canonical twin suppresses the legacy rule: the
     * fact is still in knowledge.dat, but recall must not resurrect it. */
    assert(language_taught_rule_lookup("sky", output, sizeof(output)) == 0);
    assert(reasoning_consult_query(&r, "sky", "taught", "blue", &ans) == 0);
    assert(ans.verified == 0);
    assert(ans.support == 0.0f);
    assert(ans.contradiction == 0.0f);
    assert(ans.premise_count == 0);
    kg_set_retraction_hook(NULL);

    /* --- restart: the taught fact survives, the retracted fact stays
     * retracted (design §1 step 6). --- */
    assert(ltm_init() == AGI_OK);
    assert(ltm_count() == 0);
    resource* saved = resource_alloc(RESOURCE_TYPE_FACT);
    assert(saved != NULL);
    assert(resource_set_prop(saved, "subject", "kept") == 0 ||
           resource_get_prop(saved, "subject") != NULL);
    int saved_id = ltm_store(saved);
    assert(saved_id > 0);
    assert(ltm_save() == AGI_OK);

    /* Simulate a restart: fresh legacy state reloaded from
     * knowledge.dat, the knowledge graph reloaded through its module
     * reload path (which re-adds the seed nodes/edges with dedup),
     * and the LTM pool re-read from disk. */
    /* A real restart saves the live graph on shutdown; the reload
     * path itself only discards and re-loads. Persist the retraction
     * and dispute from above before reloading so this simulates the
     * shutdown -> startup sequence rather than dropping in-memory
     * assertions (kg_save is the same call knowledge_teach uses). */
    assert(kg_save("knowledge_graph.dat") == 0);
    memset(k, 0, sizeof(*k));
    knowledge_init(k);
    assert(k->fact_count == 5);
    assert(knowledge_query(k, "sky = blue"));
    assert(knowledge_query(k, "iron = magnetic"));
    assert(k->save_dirty == 0);
    assert(knowledge_graph_reload() == 0);
    assert(taught_count("sky", "blue", ASSERT_RETRACTED) == 1);
    assert(kg_assert_get(sky_id, &got) == 0);
    assert(got.status == ASSERT_RETRACTED);
    assert(taught_count("iron", "magnetic", ASSERT_DISPUTED) == 1);
    assert(kg_assert_query_all("iron", "NOT taught", "magnetic", ASSERT_DISPUTED,
                               found, 8) == 1);
    assert(kg_dispute_count() == 1);
    assert(language_taught_rule_lookup("sky", output, sizeof(output)) == 0);
    assert(language_taught_rule_lookup("iron", output, sizeof(output)) == 1);
    assert(strcmp(output, "magnetic") == 0);
    /* Re-teaching a rule that survived the restart is a duplicate:
     * no second mirror, the retraction still stands. */
    assert(knowledge_teach(k, "sky = blue") == KNOWLEDGE_TEACH_DUPLICATE);
    assert(taught_count("sky", "blue", ASSERT_PROPOSED) == 0);
    assert(taught_count("sky", "blue", ASSERT_RETRACTED) == 1);
    assert(ltm_reload() == AGI_OK);
    assert(ltm_load((uint32_t)saved_id) != NULL);

    /* --- surfaced persistence failure: dirty, not rollback
     * (design §1 step 7, §2). --- */
    kg_cleanup();
    memset(k, 0, sizeof(*k));
    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    remove("ltm.dat");
    assert(knowledge_teach(k, "oak = tree") == KNOWLEDGE_TEACH_OK);
    assert(k->save_dirty == 0);
    assert(file_exists("knowledge.dat"));

    /* Block both saves by replacing the files with directories: the
     * atomic temp+rename replacement cannot rename a file onto a
     * directory, so both saves fail. */
    remove("knowledge.dat");
    test_rmdir("knowledge.dat");
    assert(test_mkdir("knowledge.dat") == 0);
    remove("knowledge_graph.dat");
    test_rmdir("knowledge_graph.dat");
    assert(test_mkdir("knowledge_graph.dat") == 0);
    assert(knowledge_teach(k, "ash = tree") == KNOWLEDGE_TEACH_SAVE_FAILED);
    assert(k->save_dirty == 1);
    /* The fact stays in memory (dirty) and its canonical mirror is
     * in the live store — nothing is silently dropped. */
    assert(knowledge_query(k, "ash = tree"));
    assert(taught_count("ash", "tree", ASSERT_PROPOSED) == 1);
    test_rmdir("knowledge.dat");
    test_rmdir("knowledge_graph.dat");

    /* The next successful save persists the dirty fact: nothing is lost. */
    assert(knowledge_teach(k, "elm = tree") == KNOWLEDGE_TEACH_OK);
    assert(k->save_dirty == 0);
    KnowledgeState restored;
    memset(&restored, 0, sizeof(restored));
    assert(knowledge_load(&restored) == 0);
    assert(knowledge_query(&restored, "oak = tree"));
    assert(knowledge_query(&restored, "ash = tree"));
    assert(knowledge_query(&restored, "elm = tree"));

    /* A failed replacement leaves the good file untouched: a corrupt
     * in-memory count refuses the save instead of destroying the file. */
    write_text("knowledge.dat", "1\nonly fact\n");
    char before[64] = {0};
    assert(read_file_bytes("knowledge.dat", before, sizeof(before)) > 0);
    int live_count = k->fact_count;
    k->fact_count = MAX_FACTS + 1;
    assert(knowledge_save(k) == -1);
    char after[64] = {0};
    assert(read_file_bytes("knowledge.dat", after, sizeof(after)) > 0);
    assert(strcmp(before, after) == 0);
    k->fact_count = live_count;
    assert(k->save_dirty == 1);
    assert(knowledge_save(k) == 0);
    assert(k->save_dirty == 0);

    /* Interrupted writes leave live state untouched on both stores. */
    write_text("knowledge_graph.dat", "# AGI-KG 2\n1\tbroken\tline\n");
    assert(kg_load("knowledge_graph.dat") == -1);
    assert(taught_count("oak", "tree", ASSERT_PROPOSED) == 1);
    assert(taught_count("ash", "tree", ASSERT_PROPOSED) == 1);
    assert(taught_count("elm", "tree", ASSERT_PROPOSED) == 1);
    write_text("knowledge.dat", "5\nonly one line\n");
    assert(knowledge_load_merge(k) == -1);
    assert(k->fact_count == 3);
    assert(knowledge_query(k, "oak = tree"));

    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    remove("ltm.dat");
    kg_set_retraction_hook(NULL);
    kg_cleanup();
    printf("test_teach_query_e2e: all checks passed\n");
    return 0;
}
