/* Milestone C, Stage D: migration module + taught-fact adapter +
 * retraction-hook memory wiring.
 *
 * Links migration.c, knowledge.c, knowledge_graph.c (full build, so
 * the retraction hook fires), memory.c and language.c. The event-bus
 * publish path and the language module's provider/semantic/speech
 * dependencies are stubbed here (the test never calls them); the
 * stubs are checked against the real headers by the compiler, the
 * same pattern tests/test_state_manager.c uses. Runs from the
 * repository root; its tests/.* temp files are removed at the end.
 */
#include "migration.h"
#include "tests/kg_seed_accepted.h"
#include "knowledge.h"
#include "knowledge_graph.h"
#include "memory.h"
#include "language.h"
#include "event_bus.h"
#include "io.h"
#include "model_provider.h"
#include "semantic.h"
#include "semantics.h"
#include "speech.h"
#include "semantic_web.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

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

static int taught_count(const char* subject, const char* object, int status_filter) {
    Assertion found[8];
    return kg_assert_query_all(subject, "taught", object, status_filter, found, 8);
}

int main(void) {
    remove("knowledge.dat");
    remove("tests/.migration_knowledge.dat");
    remove("tests/.migration_kg_v1.dat");
    remove("tests/.migration_kg_v2.dat");
    remove("tests/.migration_memory.dat");
    remove("tests/.migration_memory_v2.dat");

    /* --- migration_kg_triple_to_assertion: the documented upgrade --- */
    Assertion a;
    assert(migration_kg_triple_to_assertion("rain", "is_a", "precipitation", &a) == 0);
    assert(strcmp(a.subject, "rain") == 0);
    assert(strcmp(a.predicate, "is_a") == 0);
    assert(strcmp(a.object, "precipitation") == 0);
    assert(a.category == ASSERT_TESTIMONIAL);
    assert(a.source_type == SRC_LEGACY);
    assert(strcmp(a.source_id, "legacy") == 0);
    assert(strcmp(a.method, "legacy-import") == 0);
    assert(a.episode_id == -1);
    assert(a.confidence == 0.5f);
    /* Owner decision 2026-12-10: all legacy imports enter as PROPOSED,
     * including v1-triple upgrades. */
    assert(a.status == ASSERT_PROPOSED);
    assert(a.supersedes_id == -1 && a.retracts_id == -1);
    assert(a.created_at > 0 && a.updated_at > 0);
    assert(migration_kg_triple_to_assertion(NULL, "is_a", "x", &a) == -1);
    /* Loader parity: the KG loader's inline v1 upgrade accepts empty
     * fields (only the length caps reject), so this does too. */
    assert(migration_kg_triple_to_assertion("s", "", "x", &a) == 0);
    assert(strcmp(a.predicate, "") == 0);
    assert(migration_kg_triple_to_assertion("s", "p", "x", NULL) == -1);
    char long_subject[70];
    memset(long_subject, 'a', sizeof(long_subject) - 1);
    long_subject[sizeof(long_subject) - 1] = '\0';
    assert(migration_kg_triple_to_assertion(long_subject, "is_a", "x", &a) == -1);

    /* --- import: rules become taught assertions, plain facts stay --- */
    kg_cleanup();
    char long_condition[80];
    memset(long_condition, 'a', 70);
    long_condition[70] = '\0';
    char import_text[1024];
    snprintf(import_text, sizeof(import_text),
             "5\nrain = wet\nplain fact\nsnow is cold\ndogs = loyal\n%s = x\n",
             long_condition);
    write_text("tests/.migration_knowledge.dat", import_text);
    MigrationReport report;
    assert(migration_import_knowledge_facts("tests/.migration_knowledge.dat",
                                            &report) == 0);
    assert(report.total == 5);
    assert(report.imported == 2);
    assert(report.skipped == 3);
    assert(report.malformed == 0);

    Assertion found[8];
    assert(kg_assert_query_all("rain", "taught", NULL, ASSERT_PROPOSED,
                               found, 8) == 1);
    assert(strcmp(found[0].object, "wet") == 0);
    assert(found[0].category == ASSERT_TESTIMONIAL);
    assert(found[0].source_type == SRC_USER_TEACH);
    assert(strcmp(found[0].source_id, "teach") == 0);
    assert(strcmp(found[0].method, "teach") == 0);
    assert(found[0].confidence == 0.5f);
    assert(found[0].status == ASSERT_PROPOSED);
    assert(kg_assert_query_all("dogs", "taught", NULL, ASSERT_PROPOSED,
                               found, 8) == 1);
    assert(strcmp(found[0].object, "loyal") == 0);

    /* Re-import is a no-op: the identical rules are skipped, nothing
     * is duplicated. */
    assert(migration_import_knowledge_facts("tests/.migration_knowledge.dat",
                                            &report) == 0);
    assert(report.total == 5);
    assert(report.imported == 0);
    assert(report.skipped == 5);
    assert(kg_assert_query_all("rain", "taught", NULL, ASSERT_PROPOSED,
                               found, 8) == 1);
    assert(migration_import_knowledge_facts("tests/.missing_file.dat", &report) == -1);
    assert(migration_import_knowledge_facts(NULL, &report) == -1);
    assert(migration_import_knowledge_facts("tests/.migration_knowledge.dat",
                                            NULL) == -1);

    /* --- teach mirror: knowledge_add(KNOWLEDGE_SOURCE_TEACH) dual-writes --- */
    kg_cleanup();
    KnowledgeState* k = knowledge_module_state();
    assert(k != NULL);
    assert(knowledge_add(k, "cats = independent", KNOWLEDGE_SOURCE_TEACH) == 1);
    assert(taught_count("cats", "independent", ASSERT_PROPOSED) == 1);
    assert(knowledge_add(k, "cats = independent", KNOWLEDGE_SOURCE_TEACH) == 0);
    /* Seeds (-1) and observations (other module ids) do not mirror. */
    knowledge_add(k, "seed fact", -1);
    assert(taught_count("seed fact", NULL, -1) == 0);
    knowledge_add(k, "observed fact", 42);
    assert(taught_count("observed fact", NULL, -1) == 0);
    /* A teach fact without '=' is a legacy fact only. */
    knowledge_add(k, "no equals here", KNOWLEDGE_SOURCE_TEACH);
    assert(taught_count("no equals here", NULL, -1) == 0);
    /* A teach rule over the assertion field caps stays legacy-only. */
    char long_fact[128];
    snprintf(long_fact, sizeof(long_fact), "%s = y", long_condition);
    knowledge_add(k, long_fact, KNOWLEDGE_SOURCE_TEACH);
    assert(taught_count(long_condition, "y", -1) == 0);

    /* --- teach read: canonical first, legacy fallback, retraction wins --- */
    kg_cleanup();
    memset(k, 0, sizeof(*k));
    knowledge_add(k, "hello = hi there", -1);
    knowledge_add(k, "hello = canonical hi", KNOWLEDGE_SOURCE_TEACH);
    char output[256] = {0};
    /* Canonical PROPOSED taught assertion wins over the legacy list:
     * teach: writes PROPOSED only (owner decision 2026-12-10), and
     * the read path finds PROPOSED taught assertions. */
    assert(language_taught_rule_lookup("hello", output, sizeof(output)) == 1);
    assert(strcmp(output, "canonical hi") == 0);
    /* The canonical store is case-sensitive; the legacy list is the
     * case-insensitive fallback. */
    assert(language_taught_rule_lookup("HELLO", output, sizeof(output)) == 1);
    assert(strcmp(output, "hi there") == 0);
    assert(language_taught_rule_lookup("nothing matches", output,
                                       sizeof(output)) == 0);
    /* Precedence: an ACCEPTED taught assertion wins over a PROPOSED
     * one for the same input (a promoted fact outranks a merely
     * proposed one). The mirror wrote "hello" as PROPOSED above; add
     * an ACCEPTED twin directly and the lookup must prefer it. */
    Assertion promoted;
    memset(&promoted, 0, sizeof(promoted));
    strcpy(promoted.subject, "hello");
    strcpy(promoted.predicate, "taught");
    strcpy(promoted.object, "promoted hi");
    promoted.category = ASSERT_TESTIMONIAL;
    promoted.source_type = SRC_USER_TEACH;
    strcpy(promoted.source_id, "teach");
    strcpy(promoted.method, "teach");
    promoted.episode_id = -1;
    promoted.confidence = 0.5f;
    promoted.status = ASSERT_ACCEPTED;
    promoted.supersedes_id = -1;
    promoted.retracts_id = -1;
    assert(kg_seed_accepted(&promoted) > 0);
    assert(language_taught_rule_lookup("hello", output, sizeof(output)) == 1);
    assert(strcmp(output, "promoted hi") == 0);
    /* And a PROPOSED taught rule is still found when no ACCEPTED twin
     * exists: re-teach under a fresh input. */
    knowledge_add(k, "greet = salutation", KNOWLEDGE_SOURCE_TEACH);
    assert(taught_count("greet", "salutation", ASSERT_PROPOSED) == 1);
    assert(taught_count("greet", "salutation", ASSERT_ACCEPTED) == 0);
    assert(language_taught_rule_lookup("greet", output, sizeof(output)) == 1);
    assert(strcmp(output, "salutation") == 0);
    assert(language_taught_rule_lookup(NULL, output, sizeof(output)) == 0);
    assert(language_taught_rule_lookup("hello", NULL, 0) == 0);

    /* Retract the canonical twin: the legacy rule must not resurrect it. */
    knowledge_add(k, "bye = farewell", KNOWLEDGE_SOURCE_TEACH);
    assert(kg_assert_query_all("bye", "taught", NULL, ASSERT_PROPOSED,
                               found, 8) == 1);
    uint64_t bye_id = found[0].id;
    assert(kg_assert_retract(bye_id, "test retraction") == 0);
    assert(taught_count("bye", "farewell", ASSERT_RETRACTED) == 1);
    assert(language_taught_rule_lookup("bye", output, sizeof(output)) == 0);

    /* --- retraction hook: forgetting follows the assertion --- */
    MemoryState* mem = memory_module_state();
    memory_init(mem);
    Assertion link;
    memset(&link, 0, sizeof(link));
    strcpy(link.subject, "hook");
    strcpy(link.predicate, "taught");
    strcpy(link.object, "subject");
    link.category = ASSERT_TESTIMONIAL;
    link.source_type = SRC_USER_TEACH;
    strcpy(link.source_id, "teach");
    strcpy(link.method, "teach");
    link.episode_id = -1;
    link.confidence = 0.5f;
    link.status = ASSERT_PROPOSED; /* taught assertion: PROPOSED-only regime */
    link.supersedes_id = -1;
    link.retracts_id = -1;
    int64_t link_id = kg_assert_add(&link);
    assert(link_id > 0);
    assert(memory_store(mem, "plain record", MEMORY_STM, 0.5f));
    assert(memory_store_with_assertion(mem, "linked record", MEMORY_STM, 0.9f,
                                      link_id));
    assert(memory_store_with_assertion(mem, "second linked", MEMORY_LTM, 0.8f,
                                      link_id));
    assert(!memory_store_with_assertion(mem, "bad id", MEMORY_STM, 0.5f, 0));
    assert(!memory_store_with_assertion(NULL, "x", MEMORY_STM, 0.5f, link_id));
    assert(mem->stm_count == 2 && mem->ltm_count == 1);
    assert(memory_forget_by_assertion(NULL, link_id) == 0);
    assert(memory_forget_by_assertion(mem, 999999) == 0);

    kg_set_retraction_hook(memory_retraction_forget);
    assert(kg_assert_retract((uint64_t)link_id, "hook test") == 0);
    /* Both linked items are gone; the plain record survives. */
    assert(mem->stm_count == 1 && mem->ltm_count == 0);
    assert(memory_retrieve(mem, "linked") == NULL);
    assert(memory_retrieve(mem, "plain record") != NULL);
    kg_set_retraction_hook(NULL);

    /* memory_forget_by_assertion directly, and wall_time bookkeeping. */
    assert(memory_store_with_assertion(mem, "third linked", MEMORY_STM, 0.5f,
                                      link_id));
    assert(memory_forget_by_assertion(mem, link_id) == 1);
    assert(memory_forget_by_assertion(mem, link_id) == 0);
    assert(memory_retrieve(mem, "third linked") == NULL);
    MemoryItem* kept = memory_retrieve(mem, "plain record");
    assert(kept != NULL);
    assert(kept->source_assertion_id == -1);
    assert(kept->wall_time > 0);

    /* --- KG audit: side-effect-free, never touches the live store --- */
    write_text("tests/.migration_kg_v1.dat",
               "sun\tis_a\tstar\nearth\tis_a\tplanet\nbadline\nmoon\tis_a\tsatellite\n");
    assert(migration_audit_kg_v1_file("tests/.migration_kg_v1.dat", &report) == 0);
    assert(report.total == 4);
    assert(report.imported == 3);
    assert(report.malformed == 1);
    assert(report.skipped == 0);
    /* The audit did not add anything to the live store. */
    assert(taught_count("sun", "star", -1) == 0);

    write_text("tests/.migration_kg_v2.dat",
               "# AGI-KG 2\n"
               "1\trice\tis_a\tgrain\t1\t7\tlegacy\tlegacy-import\t-1\t0.5\t2\t1700000000\t1700000000\t-1\t-1\t0\t\t\n"
               "# DISPUTES\n"
               "1\t2\t1\t1700000000\n");
    assert(migration_audit_kg_v1_file("tests/.migration_kg_v2.dat", &report) == 0);
    assert(report.total == 2);
    assert(report.imported == 1);
    assert(report.skipped == 1);
    assert(report.malformed == 0);
    assert(migration_audit_kg_v1_file("tests/.missing_file.dat", &report) == -1);
    assert(migration_audit_kg_v1_file(NULL, &report) == -1);

    /* --- memory audit: v1 and v2 headers, malformed items --- */
    write_text("tests/.migration_memory.dat",
               "AGI_MEMORY 1\n0\n2\n0 0.5 0 0 4\ntest\n1 0.9 0 0 5\nhello\n");
    assert(migration_audit_memory_v1_file("tests/.migration_memory.dat",
                                          &report) == 0);
    assert(report.total == 2);
    assert(report.imported == 2);
    assert(report.malformed == 0);
    write_text("tests/.migration_memory_v2.dat",
               "AGI_MEMORY 2\n0\n1\n0 0.5 0 0 4 1700000000 42\ntest\n");
    assert(migration_audit_memory_v1_file("tests/.migration_memory_v2.dat",
                                          &report) == 0);
    assert(report.total == 1);
    assert(report.imported == 1);
    assert(report.malformed == 0);
    write_text("tests/.migration_memory.dat",
               "AGI_MEMORY 1\n0\n2\n0 0.5 0 0 4\ntest\nBAD META LINE\nhello\n");
    assert(migration_audit_memory_v1_file("tests/.migration_memory.dat",
                                          &report) == 0);
    assert(report.total == 2);
    assert(report.imported == 1);
    assert(report.malformed == 1);
    write_text("tests/.migration_memory.dat", "GARBAGE\n0\n0\n");
    assert(migration_audit_memory_v1_file("tests/.migration_memory.dat",
                                          &report) == -1);
    assert(migration_audit_memory_v1_file("tests/.missing_file.dat", &report) == -1);

    remove("knowledge.dat");
    remove("tests/.migration_knowledge.dat");
    remove("tests/.migration_kg_v1.dat");
    remove("tests/.migration_kg_v2.dat");
    remove("tests/.migration_memory.dat");
    remove("tests/.migration_memory_v2.dat");
    printf("test_migration: all checks passed\n");
    return 0;
}
