/* Handler deepening tranche 2: mind command/query handlers.
 * A bus message can add a PROPOSED assertion and query it back
 * with its status explicit; no command accepts or promotes
 * knowledge (promotion stays gated on the free-being ruling).
 * Report-sync MSG_NOTIFY payloads are retained by the existing
 * handler tests; this file pins the MSG_REQUEST commands, their
 * MSG_RESPONSE replies, and fail-closed rejection. */
#include "knowledge_graph.h"
#include "knowledge.h"
#include "learning.h"
#include "learn.h"
#include "metacognition.h"
#include "calibration.h"
#include "code_generation.h"
#include "migration.h"
#include "language.h"
#include "event_bus.h"
#include "port.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Stubs (test_knowledge_handlers precedent). */
static LanguageState fake_language;
LanguageState* language_module_state(void) { return &fake_language; }
EventBusState* event_bus_module_state(void) { return NULL; }
int event_bus_publish(EventBusState* bus, EventBusType type,
                      const char* source, const char* payload) {
    (void)bus; (void)type; (void)source; (void)payload;
    return -1;
}

static int tester_port;

static Message request(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_REQUEST;
    msg.size = size;
    msg.from_port = tester_port;
    msg.user_data = 4242;
    memcpy(msg.data, payload, size);
    return msg;
}

/* Drain one reply and check its correlation id; returns payload. */
static void take_reply(void* out, size_t size) {
    Message reply;
    assert(port_receive(get_port_manager(), tester_port, &reply) == 0);
    assert(reply.type == MSG_RESPONSE);
    assert(reply.user_data == 4242);
    assert(reply.size == size);
    memcpy(out, reply.data, size);
}

static void test_knowledge_graph(void) {
    KgCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = KG_COMMAND_ADD_PROPOSED;
    strcpy(cmd.subject, "sky");
    strcpy(cmd.predicate, "is");
    strcpy(cmd.object, "blue");
    Message msg = request(&cmd, sizeof(cmd));
    assert(knowledge_graph_handle_message(&msg) == 0);
    KgCommandReplyMsg reply;
    take_reply(&reply, sizeof(reply));
    assert(reply.result == ASSERT_PROPOSED); /* never ACCEPTED */
    assert(reply.id > 0 && reply.count == 1);
    assert(strcmp(reply.object, "blue") == 0);

    /* Duplicate add reports the existing assertion, adds nothing. */
    msg = request(&cmd, sizeof(cmd));
    assert(knowledge_graph_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == ASSERT_PROPOSED && reply.count == 1);

    /* Query back with explicit status: PROPOSED found, ACCEPTED not. */
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = KG_COMMAND_QUERY;
    cmd.status_filter = ASSERT_PROPOSED;
    strcpy(cmd.subject, "sky");
    msg = request(&cmd, sizeof(cmd));
    assert(knowledge_graph_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == ASSERT_PROPOSED && reply.count == 1);
    assert(strcmp(reply.object, "blue") == 0);

    cmd.status_filter = ASSERT_ACCEPTED;
    msg = request(&cmd, sizeof(cmd));
    assert(knowledge_graph_handle_message(&msg) == -1);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 0 && reply.count == 0 && reply.id == -1);

    /* Remote commands and malformed padding reject untouched. */
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = KG_COMMAND_ADD_PROPOSED;
    strcpy(cmd.subject, "evil");
    strcpy(cmd.predicate, "is");
    strcpy(cmd.object, "accepted");
    msg = request(&cmd, sizeof(cmd));
    msg.is_remote = 1;
    assert(knowledge_graph_handle_message(&msg) == -1);
    cmd.subject[10] = 'x'; /* nonzero padding */
    msg = request(&cmd, sizeof(cmd));
    assert(knowledge_graph_handle_message(&msg) == -1);
    Assertion found[1];
    assert(kg_assert_query_all("evil", NULL, NULL, -1, found, 1) == 0);
}

static void test_knowledge(void) {
    KnowledgeCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = KNOWLEDGE_COMMAND_TEACH;
    strcpy(cmd.fact, "rain = wet ground");
    Message msg = request(&cmd, sizeof(cmd));
    assert(knowledge_handle_message(&msg) == 0);
    KnowledgeCommandReplyMsg reply;
    take_reply(&reply, sizeof(reply));
    assert(reply.result == KNOWLEDGE_TEACH_OK);
    /* Canonical mirror is PROPOSED only. */
    Assertion found[4];
    assert(kg_assert_query_all("rain", "taught", "wet ground",
                               ASSERT_PROPOSED, found, 4) == 1);
    assert(kg_assert_query_all("rain", "taught", "wet ground",
                               ASSERT_ACCEPTED, found, 4) == 0);

    cmd.command = KNOWLEDGE_COMMAND_QUERY;
    msg = request(&cmd, sizeof(cmd));
    assert(knowledge_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 1);

    strcpy(cmd.fact, "snow = dry ground");
    msg = request(&cmd, sizeof(cmd));
    assert(knowledge_handle_message(&msg) == -1);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 0);
}

static void test_learning_and_learn(void) {
    LearningCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = LEARNING_COMMAND_ACQUIRE_SKILL;
    strcpy(cmd.name, "juggling");
    Message msg = request(&cmd, sizeof(cmd));
    assert(learning_handle_message(&msg) == 0);
    LearningCommandReplyMsg reply;
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 1 && reply.value == 0);
    assert(reply.value_f > 0.0f && reply.value_f < 0.8f);

    cmd.command = LEARNING_COMMAND_PRACTICE_SKILL;
    msg = request(&cmd, sizeof(cmd));
    assert(learning_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 1 && reply.value == 1);
    /* Bare practice never marks the skill learned. */
    assert(learning_module_state()->skills[0].learned == 0);

    cmd.command = LEARNING_COMMAND_QUERY_SKILL;
    strcpy(cmd.name, "teleportation");
    msg = request(&cmd, sizeof(cmd));
    assert(learning_handle_message(&msg) == -1);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 0);

    LearnCommandMsg lcmd;
    memset(&lcmd, 0, sizeof(lcmd));
    lcmd.command = LEARN_COMMAND_ADD_TEACHER;
    lcmd.value = 0.9f;
    strcpy(lcmd.text2, "mentor");
    msg = request(&lcmd, sizeof(lcmd));
    assert(learn_handle_message(&msg) == 0);
    LearnCommandReplyMsg lreply;
    take_reply(&lreply, sizeof(lreply));
    assert(lreply.result == 1 && lreply.value == 1);

    memset(&lcmd, 0, sizeof(lcmd));
    lcmd.command = LEARN_COMMAND_FROM_TEACHER;
    strcpy(lcmd.text, "gravity");
    strcpy(lcmd.text2, "mentor");
    msg = request(&lcmd, sizeof(lcmd));
    assert(learn_handle_message(&msg) == 0);
    take_reply(&lreply, sizeof(lreply));
    assert(lreply.result == 1);

    memset(&lcmd, 0, sizeof(lcmd));
    lcmd.command = LEARN_COMMAND_RECALL;
    strcpy(lcmd.text, "gravity");
    msg = request(&lcmd, sizeof(lcmd));
    assert(learn_handle_message(&msg) == 0);
    take_reply(&lreply, sizeof(lreply));
    assert(lreply.result >= 0 && lreply.value == 1);

    strcpy(lcmd.text, "antigravity");
    msg = request(&lcmd, sizeof(lcmd));
    assert(learn_handle_message(&msg) == -1);
    take_reply(&lreply, sizeof(lreply));
    assert(lreply.result == -1);
}

static void test_metacognition_and_calibration(void) {
    MetacognitionCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = METACOGNITION_COMMAND_OBSERVE_PREDICTION;
    cmd.prediction_id = 77;
    cmd.confidence = 0.8f;
    strcpy(cmd.source, "tester");
    Message msg = request(&cmd, sizeof(cmd));
    assert(metacognition_handle_message(&msg) == 0);
    MetacognitionCommandReplyMsg reply;
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 1 && reply.value == 1);
    assert(metacognition_prediction_open(77));

    memset(&cmd, 0, sizeof(cmd));
    cmd.command = METACOGNITION_COMMAND_OBSERVE_OUTCOME;
    cmd.prediction_id = 77;
    cmd.correct = 1;
    msg = request(&cmd, sizeof(cmd));
    assert(metacognition_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 1 && reply.value == 0);
    assert(!metacognition_prediction_open(77));
    assert(calibration_count_for("tester") == 1);

    /* Orphan outcome: counted, no calibration record fabricated. */
    cmd.prediction_id = 78;
    msg = request(&cmd, sizeof(cmd));
    assert(metacognition_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 0);
    assert(calibration_count() == 1);

    memset(&cmd, 0, sizeof(cmd));
    cmd.command = METACOGNITION_COMMAND_SHOULD_ABSTAIN;
    cmd.confidence = 0.5f;
    strcpy(cmd.source, "tester");
    msg = request(&cmd, sizeof(cmd));
    assert(metacognition_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 0); /* at threshold: proceed */
    cmd.confidence = 0.1f;
    msg = request(&cmd, sizeof(cmd));
    assert(metacognition_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 1 && reply.text[0] != 0);

    CalibrationCommandMsg ccmd;
    memset(&ccmd, 0, sizeof(ccmd));
    ccmd.command = CALIBRATION_COMMAND_RECORD;
    ccmd.prediction_id = 90;
    ccmd.confidence = 1.0f;
    ccmd.outcome = 0;
    strcpy(ccmd.source, "tester");
    msg = request(&ccmd, sizeof(ccmd));
    assert(calibration_handle_message(&msg) == 0);
    CalibrationCommandReplyMsg creply;
    take_reply(&creply, sizeof(creply));
    assert(creply.result == 1 && creply.value == 2);
    /* Brier: ((0.8-1)^2 + (1-0)^2) / 2 = 0.52 */
    assert(fabsf(creply.value_f - 0.52f) < 0.001f);

    memset(&ccmd, 0, sizeof(ccmd));
    ccmd.command = CALIBRATION_COMMAND_QUERY_BRIER;
    strcpy(ccmd.source, "nobody");
    msg = request(&ccmd, sizeof(ccmd));
    assert(calibration_handle_message(&msg) == 0);
    take_reply(&creply, sizeof(creply));
    assert(creply.result == 0 && creply.value == 0);
    assert(creply.value_f == -1.0f);
}

static void test_code_generation(void) {
    CodegenCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = CODEGEN_COMMAND_INTERPRET;
    cmd.code_len = 4;
    cmd.const_count = 2;
    cmd.step_budget = 100;
    cmd.constants[0] = 2.0f;
    cmd.constants[1] = 3.0f;
    cmd.ops[0] = CG_OP_PUSH_CONST; cmd.args[0] = 0;
    cmd.ops[1] = CG_OP_PUSH_CONST; cmd.args[1] = 1;
    cmd.ops[2] = CG_OP_ADD;
    cmd.ops[3] = CG_OP_EMIT;
    strcpy(cmd.experiment_id, "tranche2-test");
    Message msg = request(&cmd, sizeof(cmd));
    assert(code_generation_handle_message(&msg) == 0);
    CodegenCommandReplyMsg reply;
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 1 && reply.value_f == 5.0f);
    assert(reply.value > 0);

    /* Empty experiment id rejects: no record, no run. */
    cmd.experiment_id[0] = 0;
    msg = request(&cmd, sizeof(cmd));
    assert(code_generation_handle_message(&msg) == -1);

    /* String ops have no strings in the command spec: reject. */
    strcpy(cmd.experiment_id, "tranche2-test");
    cmd.ops[0] = CG_OP_KG_ASSERT;
    msg = request(&cmd, sizeof(cmd));
    assert(code_generation_handle_message(&msg) == -1);
    take_reply(&reply, sizeof(reply));
}

static void test_migration(void) {
    MigrationCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = MIGRATION_COMMAND_AUDIT_TRIPLE;
    strcpy(cmd.subject, "legacy");
    strcpy(cmd.predicate, "is");
    strcpy(cmd.object, "proposed");
    Message msg = request(&cmd, sizeof(cmd));
    assert(migration_handle_message(&msg) == 0);
    MigrationCommandReplyMsg reply;
    take_reply(&reply, sizeof(reply));
    assert(reply.result == ASSERT_PROPOSED && reply.value == -1);
    Assertion found[1];
    assert(kg_assert_query_all("legacy", NULL, NULL, -1, found, 1) == 0);

    cmd.command = MIGRATION_COMMAND_IMPORT_TRIPLE;
    msg = request(&cmd, sizeof(cmd));
    assert(migration_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == ASSERT_PROPOSED && reply.value > 0);
    assert(migration_module_state()->last_import.imported == 1);
    assert(migration_module_state()->import_runs == 1);

    /* Re-import is a skipped duplicate, never a promotion. */
    msg = request(&cmd, sizeof(cmd));
    assert(migration_handle_message(&msg) == 0);
    take_reply(&reply, sizeof(reply));
    assert(reply.result == 0);
    assert(migration_module_state()->last_import.skipped == 1);
    assert(kg_assert_query_all("legacy", "is", "proposed",
                               ASSERT_ACCEPTED, found, 1) == 0);
}

int main(void) {
    port_manager_init(get_port_manager());
    tester_port = port_create(get_port_manager(), "tester");
    assert(tester_port >= 0);
    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    kg_cleanup();
    assert(kg_init() == 0);
    knowledge_init(NULL);
    learning_init(learning_module_state());
    learn_init(learn_module_state());
    metacognition_init(metacognition_module_state());
    calibration_init(calibration_module_state());
    code_generation_init(code_generation_module_state());
    migration_init(migration_module_state());

    test_knowledge_graph();
    test_knowledge();
    test_learning_and_learn();
    test_metacognition_and_calibration();
    test_code_generation();
    test_migration();

    remove("knowledge.dat");
    remove("knowledge_graph.dat");
    printf("test_mind_command_handlers: OK\n");
    return 0;
}
