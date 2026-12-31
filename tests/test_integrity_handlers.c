/* Dummy-handler tranche 42: integrity-cluster handler
 * contracts. Accept records/validates exactly; unknown
 * types and malformed payloads reject (-1) with state
 * untouched; nothing fabricates a program result, import,
 * experiment outcome, awareness, abstention, or score —
 * validation, interpretation, importing, completing,
 * rolling back, reflecting, observing, abstaining, and
 * recording stay explicit caller actions. */
#include "code_generation.h"
#include "migration.h"
#include "experiments.h"
#include "identity.h"
#include "metacognition.h"
#include "calibration.h"
#include "port.h"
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


/* Stubs for symbols language.c / knowledge_graph.c reference
 * but this test never calls (test_migration precedent). */
EventBusState* event_bus_module_state(void) { return NULL; }
int event_bus_publish(EventBusState* bus, EventBusType type,
                      const char* source, const char* payload) {
    (void)bus; (void)type; (void)source; (void)payload;
    return -1;
}
IOState* io_module_state(void) { return NULL; }
void io_write(IOState* io, const char* msg) {
    (void)io; (void)msg;
}
int agi_model_generate(const char* context, const char* input,
                       char* output, size_t output_size) {
    (void)context; (void)input; (void)output; (void)output_size;
    return 0;
}
agi_status semantic_web_init(void) { return AGI_OK; }
agi_status semantic_web_save(void) { return AGI_OK; }
void semantic_web_learn_from_input(const char* input) {
    (void)input;
}
int semantic_web_generate(const char* input, char* output,
                          int output_size) {
    (void)input; (void)output; (void)output_size;
    return 0;
}
int semantic_web_node_count(void) { return 0; }
const web_node* semantic_web_node(int idx) {
    (void)idx;
    return NULL;
}
int semantic_web_find(const char* word) {
    (void)word;
    return -1;
}
void semantic_init(void) { }
void semantic_analyze(const char* input, semantic_analysis* out) {
    (void)input; (void)out;
}
void semantic_feed_web(const semantic_analysis* analysis) {
    (void)analysis;
}
void semantics_init(void) { }
void semantics_resolve_context(semantic_analysis* analysis) {
    (void)analysis;
}
void semantics_process(const semantic_analysis* analysis,
                       char* meaning, int meaning_size) {
    (void)analysis; (void)meaning; (void)meaning_size;
}
void speech_say_text(const char* text) { (void)text; }

static Message notify(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_NOTIFY;
    msg.size = size;
    memcpy(msg.data, payload, size);
    return msg;
}

static void reject_all_types(int (*handler)(const Message*),
                             const void* payload, size_t size) {
    Message msg = notify(payload, size);
    msg.type = MSG_REQUEST;
    assert(handler(&msg) == -1);
    msg = notify(payload, size - 1);
    assert(handler(&msg) == -1);
    msg = notify(payload, size);
    msg.size = size + 1;
    assert(handler(&msg) == -1);
    assert(handler(NULL) == -1);
}

static void test_code_generation(void) {
    assert(sizeof(CodeGenerationReportMsg) <= MAX_MESSAGE_SIZE);
    CodeGenerationState* s = code_generation_module_state();
    code_generation_init(s);
    code_generation_init(NULL);

    CodeGenerationReportMsg good;
    memset(&good, 0, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(code_generation_handle_message(&msg) == 0);
    reject_all_types(code_generation_handle_message,
                     &good, sizeof(good));

    /* Claiming a validation result rejects untouched. */
    CodeGenerationReportMsg bad = good;
    bad.programs_validated = 1;
    msg = notify(&bad, sizeof(bad));
    assert(code_generation_handle_message(&msg) == -1);
    assert(s->programs_validated == 0);

    /* Explicit path still works; oversize id never truncates. */
    CodegenProgram p;
    char long_id[80];
    memset(long_id, 'x', sizeof(long_id) - 1);
    long_id[sizeof(long_id) - 1] = '\0';
    codegen_program_init(&p, long_id);
    assert(p.experiment_id[0] == '\0');
    codegen_program_init(&p, "test-integrity-1");
    p.code[0] = (CodegenInstr){CG_OP_HALT, 0};
    p.code_len = 1;
    assert(codegen_validate(&p) == AGI_OK);
    assert(s->programs_validated == 1);
    good.programs_validated = 1;
    msg = notify(&good, sizeof(good));
    assert(code_generation_handle_message(&msg) == 0);

    /* Non-finite constants reject instead of interpreting. */
    p.constants[0] = NAN;
    p.const_count = 1;
    assert(codegen_validate(&p) == AGI_ERR_INVALID);
    assert(s->programs_rejected == 1);

    for (int i = 0; i < 200; i++) code_generation_run(s);
    assert(s->run_count == 200);
    good.run_count = 200;
    good.programs_rejected = 1;
    msg = notify(&good, sizeof(good));
    assert(code_generation_handle_message(&msg) == 0);
    code_generation_cleanup(s);
    assert(s->run_count == 0);
}

static void test_migration(void) {
    assert(sizeof(MigrationReportMsg) <= MAX_MESSAGE_SIZE);
    MigrationState* s = migration_module_state();
    migration_init(s);
    migration_init(NULL);

    MigrationReportMsg good;
    memset(&good, 0, sizeof(good));
    Message msg = notify(&good, sizeof(good));
    assert(migration_handle_message(&msg) == 0);
    reject_all_types(migration_handle_message, &good, sizeof(good));

    /* Claiming an import rejects untouched. */
    MigrationReportMsg bad = good;
    bad.imported = 1;
    bad.total = 1;
    bad.import_runs = 1;
    msg = notify(&bad, sizeof(bad));
    assert(migration_handle_message(&msg) == -1);
    assert(s->import_runs == 0 && s->last_import.total == 0);

    /* Incoherent counts reject even if they matched. */
    bad = good;
    bad.skipped = 1;
    msg = notify(&bad, sizeof(bad));
    assert(migration_handle_message(&msg) == -1);

    for (int i = 0; i < 200; i++) migration_run(s);
    assert(s->import_runs == 0);
    migration_cleanup(s);
}

static void test_experiments(void) {
    assert(sizeof(ExperimentsReportMsg) <= MAX_MESSAGE_SIZE);
    ExperimentsState* s = experiments_module_state();
    experiments_init(s);
    experiments_init(NULL);
    assert(s->experiment_count == 0 && s->next_id == 1);

    ExperimentsReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.name, "trial");
    strcpy(good.target_module, "learning");
    good.baseline_score = 0.5f;
    good.candidate_score = -1.0f;
    good.status = EXPERIMENT_DRAFT;
    good.experiment_count = 1;
    good.next_id = 2;
    Message msg = notify(&good, sizeof(good));
    assert(experiments_handle_message(&msg) == 0);
    assert(s->experiment_count == 1 && s->next_id == 2);
    assert(s->experiments[0].id == 1);
    assert(s->experiments[0].candidate_score == -1.0f);
    assert(s->experiments[0].status == EXPERIMENT_DRAFT);
    reject_all_types(experiments_handle_message,
                     &good, sizeof(good));
    assert(s->experiment_count == 1);

    /* Duplicate, completion, and score claims reject. */
    ExperimentsReportMsg bad = good;
    bad.experiment_count = 2;
    bad.next_id = 3;
    msg = notify(&bad, sizeof(bad));
    assert(experiments_handle_message(&msg) == -1);
    strcpy(bad.name, "other");
    bad.status = EXPERIMENT_COMPLETE;
    msg = notify(&bad, sizeof(bad));
    assert(experiments_handle_message(&msg) == -1);
    bad.status = EXPERIMENT_DRAFT;
    bad.candidate_score = 0.9f;
    msg = notify(&bad, sizeof(bad));
    assert(experiments_handle_message(&msg) == -1);
    assert(s->experiment_count == 1);

    /* Explicit create/complete: candidate unreported until
     * complete; truncation and re-completion reject. */
    int id = experiments_create(s, "second", "learning", 0.4f);
    assert(id == 2);
    assert(experiments_latest(s)->candidate_score == -1.0f);
    assert(experiments_create(s, "second", "learning", 0.4f) == -1);
    char long_name[64];
    memset(long_name, 'y', sizeof(long_name) - 1);
    long_name[sizeof(long_name) - 1] = '\0';
    assert(experiments_create(s, long_name, "learning", 0.4f) == -1);
    assert(experiments_complete(s, id, NAN) == -1);
    assert(experiments_complete(s, id, 0.6f) == 0);
    assert(experiments_complete(s, id, 0.7f) == -1);
    assert(experiments_latest(s)->candidate_score == 0.6f);

    for (int i = 0; i < 200; i++) experiments_run(s);
    assert(s->experiment_count == 2);
    experiments_cleanup(s);
    assert(s->experiment_count == 0 && s->next_id == 1);
}

static void test_identity(void) {
    assert(sizeof(IdentityReportMsg) <= MAX_MESSAGE_SIZE);
    IdentityState* s = identity_module_state();
    identity_init(s);
    identity_init(NULL);
    /* Seeds emotion/heart read, preserved exactly. */
    assert(s->self_awareness == 0.5f);
    assert(s->reward_prob == 0.7f);
    assert(s->model_count == 3);
    assert(strcmp(s->self_model[0], "i_exist") == 0);

    IdentityReportMsg good;
    memset(&good, 0, sizeof(good));
    strcpy(good.entry, "i_am_a_friend");
    good.model_count = 4;
    good.reward_prob = s->reward_prob;
    good.reward_amount = s->reward_amount;
    good.penalty_amount = s->penalty_amount;
    good.self_awareness = s->self_awareness;
    good.last_reflection = (int64_t)s->last_reflection;
    Message msg = notify(&good, sizeof(good));
    assert(identity_handle_message(&msg) == 0);
    assert(s->model_count == 4);
    assert(strcmp(s->self_model[3], "i_am_a_friend") == 0);
    reject_all_types(identity_handle_message, &good, sizeof(good));
    assert(s->model_count == 4);

    /* Claiming different awareness rejects untouched. */
    IdentityReportMsg bad = good;
    strcpy(bad.entry, "i_am_omniscient");
    bad.model_count = 5;
    bad.self_awareness = 1.0f;
    msg = notify(&bad, sizeof(bad));
    assert(identity_handle_message(&msg) == -1);
    assert(s->model_count == 4 && s->self_awareness == 0.5f);
    /* Duplicate entry rejects. */
    bad.self_awareness = 0.5f;
    strcpy(bad.entry, "i_exist");
    msg = notify(&bad, sizeof(bad));
    assert(identity_handle_message(&msg) == -1);

    /* Totals-only assertion. */
    IdentityReportMsg totals;
    memset(&totals, 0, sizeof(totals));
    totals.model_count = 4;
    totals.reward_prob = s->reward_prob;
    totals.reward_amount = s->reward_amount;
    totals.penalty_amount = s->penalty_amount;
    totals.self_awareness = s->self_awareness;
    totals.last_reflection = (int64_t)s->last_reflection;
    msg = notify(&totals, sizeof(totals));
    assert(identity_handle_message(&msg) == 0);

    for (int i = 0; i < 200; i++) identity_run(s);
    assert(s->model_count == 4 && s->self_awareness == 0.5f);
    identity_reflect(NULL);
    identity_cleanup(s);
    assert(s->model_count == 3 && s->self_awareness == 0.5f);
}

static void test_metacognition(void) {
    assert(sizeof(MetacognitionReportMsg) <= MAX_MESSAGE_SIZE);
    calibration_init(calibration_module_state());
    MetacognitionState* s = metacognition_module_state();
    metacognition_init(s);
    metacognition_init(NULL);
    assert(s->abstain_threshold == 0.5f);
    assert(s->abstain_brier_limit == 0.25f);
    assert(s->abstain_min_samples == 10);
    assert(s->prediction_timeout_ms == 60000);

    MetacognitionReportMsg good;
    memset(&good, 0, sizeof(good));
    good.abstain_threshold = 0.5f;
    good.abstain_brier_limit = 0.25f;
    good.abstain_min_samples = 10;
    good.prediction_timeout_ms = 60000;
    Message msg = notify(&good, sizeof(good));
    assert(metacognition_handle_message(&msg) == 0);
    reject_all_types(metacognition_handle_message,
                     &good, sizeof(good));

    /* Claiming an abstention rejects untouched. */
    MetacognitionReportMsg bad = good;
    bad.abstentions = 1;
    msg = notify(&bad, sizeof(bad));
    assert(metacognition_handle_message(&msg) == -1);
    assert(s->abstentions == 0);

    /* Explicit path preserved; malformed explicit calls
     * record nothing. */
    metacognition_observe_prediction(1, NAN, "cognition");
    assert(s->open_count == 0 && s->predictions_observed == 0);
    metacognition_observe_prediction(1, 0.8f, "cognition");
    metacognition_observe_prediction(1, 0.8f, "cognition");
    assert(s->open_count == 1 && s->predictions_observed == 1);
    metacognition_observe_outcome(1, 2);
    assert(s->open_count == 1 && s->outcomes_observed == 0);
    metacognition_observe_outcome(1, 1);
    assert(s->open_count == 0 && s->outcomes_observed == 1);
    assert(calibration_count() == 1);
    char reason[128];
    assert(metacognition_should_abstain("cognition", NAN,
                                        reason, sizeof(reason)));
    assert(s->abstentions == 1);
    metacognition_record_impasse(NULL);
    assert(metacognition_impasse_count() == 0);
    metacognition_record_conflict("sky", NULL);
    assert(s->conflict_count == 0);

    good.predictions_observed = 1;
    good.outcomes_observed = 1;
    good.abstentions = 1;
    msg = notify(&good, sizeof(good));
    assert(metacognition_handle_message(&msg) == 0);

    for (int i = 0; i < 200; i++) metacognition_run(s);
    assert(s->expired_predictions == 0);
    metacognition_cleanup(s);
    assert(s->predictions_observed == 0);
}

static void test_calibration(void) {
    assert(sizeof(CalibrationReportMsg) <= MAX_MESSAGE_SIZE);
    calibration_init(calibration_module_state());
    calibration_init(NULL);
    assert(calibration_count() == 0);
    assert(calibration_brier() == -1.0f);

    CalibrationReportMsg good;
    memset(&good, 0, sizeof(good));
    good.brier = -1.0f;
    Message msg = notify(&good, sizeof(good));
    assert(calibration_handle_message(&msg) == 0);
    reject_all_types(calibration_handle_message,
                     &good, sizeof(good));

    /* Claiming a perfect score rejects untouched. */
    CalibrationReportMsg bad = good;
    bad.brier = 0.0f;
    msg = notify(&bad, sizeof(bad));
    assert(calibration_handle_message(&msg) == -1);
    assert(calibration_count() == 0);

    /* Explicit recording preserved; NaN/oversize/space
     * sources record nothing instead of truncating. */
    assert(calibration_record(1, NAN, 1, "test") == AGI_ERR_INVALID);
    assert(calibration_record(1, 0.5f, 1, "has space") ==
           AGI_ERR_INVALID);
    char long_source[40];
    memset(long_source, 'z', sizeof(long_source) - 1);
    long_source[sizeof(long_source) - 1] = '\0';
    assert(calibration_record(1, 0.5f, 1, long_source) ==
           AGI_ERR_INVALID);
    assert(calibration_count() == 0);
    assert(calibration_record(1, 1.0f, 1, "perfect") == AGI_OK);
    assert(calibration_brier() == 0.0f);

    good.count = 1;
    good.brier = 0.0f;
    msg = notify(&good, sizeof(good));
    assert(calibration_handle_message(&msg) == 0);

    for (int i = 0; i < 200; i++) {
        calibration_run(calibration_module_state());
    }
    assert(calibration_count() == 1);
    calibration_cleanup(calibration_module_state());
    assert(calibration_count() == 0);
    assert(calibration_brier() == -1.0f);
}

int main(void) {
    test_code_generation();
    test_migration();
    test_experiments();
    test_identity();
    test_metacognition();
    test_calibration();
    printf("test_integrity_handlers: OK\n");
    return 0;
}
