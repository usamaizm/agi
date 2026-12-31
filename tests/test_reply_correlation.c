#include "goal.h"
#include "io.h"
#include "safety.h"
#include "speech.h"
#include "port.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "protocols.h"
#include "sensors.h"
#include "accumulators.h"
#include "planning.h"
#include "evaluator.h"
#include "autonomous.h"
#include "drive.h"
#include "aspirations.h"
#include "semantic_memory.h"
#include "consolidation.h"
#include "recall.h"
#include "history.h"
#include "notes.h"
#include "brain.h"
#include "vitals.h"
#include "cognition.h"
#include <math.h>

/* reply-corr-1 suite (goal/io/safety/speech) */


/* Reply correlation: the four MSG_REQUEST command handlers that
 * used to answer only via their return code (goal, io, safety,
 * speech) now also send one MSG_RESPONSE echoing the request's
 * correlation id (Message.user_data) to the requester's port,
 * per docs/PROTOCOLS.md section 5. Malformed, unknown, and
 * remote-origin commands get no reply; requests from the system
 * port (-1) get none either. working_memory already replied and
 * is covered by test_message_path. */

static PortManager* rc1_pm;
static int rc1_client_port;

static Message rc1_request(uintptr_t corr) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_REQUEST;
    msg.from_port = rc1_client_port;
    msg.user_data = corr;
    return msg;
}

static int rc1_recv_reply(Message* out) {
    return port_receive(rc1_pm, rc1_client_port, out);
}

static void rc1_assert_no_reply(void) {
    Message out;
    assert(port_available(rc1_pm, rc1_client_port) == 0);
    assert(rc1_recv_reply(&out) == -1);
}

static int rc1_main(void) {
    rc1_pm = get_port_manager();
    port_manager_init(rc1_pm);
    rc1_client_port = port_create(rc1_pm, "client");
    assert(rc1_client_port >= 0);
    assert(port_create(rc1_pm, "goal") >= 0);
    assert(port_create(rc1_pm, "io") >= 0);
    assert(port_create(rc1_pm, "safety") >= 0);
    assert(port_create(rc1_pm, "speech") >= 0);

    goal_init(goal_module_state());
    io_init(io_module_state());
    safety_init(safety_module_state());
    speech_init(speech_module_state());

    /* goal: create replies with the new goal's status. */
    Message msg = rc1_request(101);
    GoalCommandMsg cmd;
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = GOAL_COMMAND_CREATE;
    cmd.id = 7;
    cmd.priority = 0.5f;
    memcpy(cmd.description, "learn", sizeof("learn"));
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == 0);
    Message out;
    assert(rc1_recv_reply(&out) == 0);
    assert(out.type == MSG_RESPONSE);
    assert(out.user_data == 101);
    assert(out.size == sizeof(GoalCommandReplyMsg));
    GoalCommandReplyMsg greply;
    memcpy(&greply, out.data, sizeof(greply));
    assert(greply.command == GOAL_COMMAND_CREATE);
    assert(greply.id == 7 && greply.result == 0);
    assert(greply.status == GOAL_PENDING && greply.progress == 0.0f);
    rc1_assert_no_reply(); /* exactly one reply */

    /* goal: duplicate create is API-rejected and still replies. */
    msg = rc1_request(102);
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == -1);
    assert(rc1_recv_reply(&out) == 0);
    assert(out.type == MSG_RESPONSE && out.user_data == 102);
    memcpy(&greply, out.data, sizeof(greply));
    assert(greply.result == -1 && greply.status == GOAL_PENDING);

    /* goal: activate + update reply with state after the command. */
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = GOAL_COMMAND_ACTIVATE;
    cmd.id = 7;
    msg = rc1_request(103);
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == 0);
    assert(rc1_recv_reply(&out) == 0 && out.user_data == 103);
    memcpy(&greply, out.data, sizeof(greply));
    assert(greply.result == 0 && greply.status == GOAL_ACTIVE);

    memset(&cmd, 0, sizeof(cmd));
    cmd.command = GOAL_COMMAND_UPDATE;
    cmd.id = 7;
    cmd.progress = 0.25f;
    msg = rc1_request(104);
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == 0);
    assert(rc1_recv_reply(&out) == 0 && out.user_data == 104);
    memcpy(&greply, out.data, sizeof(greply));
    assert(greply.result == 0 && greply.progress == 0.25f);

    /* goal: unknown id replies result -1, status -1. */
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = GOAL_COMMAND_COMPLETE;
    cmd.id = 99;
    msg = rc1_request(105);
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == -1);
    assert(rc1_recv_reply(&out) == 0 && out.user_data == 105);
    memcpy(&greply, out.data, sizeof(greply));
    assert(greply.result == -1 && greply.status == -1);

    /* goal: malformed (padded description), unknown command, and
     * remote-origin commands get no reply, state untouched. */
    memset(&cmd, 0, sizeof(cmd));
    cmd.command = GOAL_COMMAND_CREATE;
    cmd.id = 8;
    cmd.priority = 0.5f;
    memcpy(cmd.description, "x", 2);
    cmd.description[5] = 'y'; /* nonzero padding */
    msg = rc1_request(106);
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == -1);
    rc1_assert_no_reply();
    assert(goal_module_state()->goal_count == 1);

    memset(&cmd, 0, sizeof(cmd));
    cmd.command = 42;
    cmd.id = 7;
    msg = rc1_request(107);
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == -1);
    rc1_assert_no_reply();

    memset(&cmd, 0, sizeof(cmd));
    cmd.command = GOAL_COMMAND_COMPLETE;
    cmd.id = 7;
    msg = rc1_request(108);
    msg.is_remote = 1;
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == -1);
    rc1_assert_no_reply();

    /* goal: system-port request still executes, gets no reply. */
    msg = rc1_request(109);
    msg.from_port = -1;
    memcpy(msg.data, &cmd, sizeof(cmd));
    msg.size = sizeof(cmd);
    assert(goal_handle_message(&msg) == 0);
    rc1_assert_no_reply();

    /* io: output request acknowledged; notify is not. */
    msg = rc1_request(201);
    memcpy(msg.data, "hello", sizeof("hello"));
    msg.size = sizeof("hello");
    assert(io_handle_message(&msg) == 0);
    assert(rc1_recv_reply(&out) == 0);
    assert(out.type == MSG_RESPONSE && out.user_data == 201);
    assert(out.size == sizeof(IoCommandReplyMsg));
    IoCommandReplyMsg ireply;
    memcpy(&ireply, out.data, sizeof(ireply));
    assert(ireply.result == 0 && ireply.queued_bytes == 5);
    rc1_assert_no_reply();

    msg = rc1_request(202);
    msg.type = MSG_NOTIFY;
    memcpy(msg.data, "input line", sizeof("input line"));
    msg.size = sizeof("input line");
    assert(io_handle_message(&msg) == 0);
    rc1_assert_no_reply();

    msg = rc1_request(203); /* malformed: no NUL terminator */
    memcpy(msg.data, "abc", 3);
    msg.size = 3;
    assert(io_handle_message(&msg) == -1);
    rc1_assert_no_reply();

    /* safety: allowed and blocked both reply; malformed does not. */
    msg = rc1_request(301);
    memcpy(msg.data, "read_sensor", sizeof("read_sensor"));
    msg.size = sizeof("read_sensor");
    assert(safety_handle_message(&msg) == 0);
    assert(rc1_recv_reply(&out) == 0);
    assert(out.type == MSG_RESPONSE && out.user_data == 301);
    assert(out.size == sizeof(SafetyCommandReplyMsg));
    SafetyCommandReplyMsg sreply;
    memcpy(&sreply, out.data, sizeof(sreply));
    assert(sreply.allowed == 1 && sreply.violations == 0);

    msg = rc1_request(302);
    memcpy(msg.data, "network", sizeof("network"));
    msg.size = sizeof("network");
    assert(safety_handle_message(&msg) == -1);
    assert(rc1_recv_reply(&out) == 0 && out.user_data == 302);
    memcpy(&sreply, out.data, sizeof(sreply));
    assert(sreply.allowed == 0 && sreply.violations == 1);
    rc1_assert_no_reply();

    msg = rc1_request(303);
    memcpy(msg.data, "x", 1); /* no NUL */
    msg.size = 1;
    assert(safety_handle_message(&msg) == -1);
    rc1_assert_no_reply();
    assert(safety_module_state()->violations == 1);

    /* speech: stored text acknowledged, speaking honestly 0. */
    msg = rc1_request(401);
    memcpy(msg.data, "say this", sizeof("say this"));
    msg.size = sizeof("say this");
    assert(speech_handle_message(&msg) == 0);
    assert(rc1_recv_reply(&out) == 0);
    assert(out.type == MSG_RESPONSE && out.user_data == 401);
    assert(out.size == sizeof(SpeechCommandReplyMsg));
    SpeechCommandReplyMsg preply;
    memcpy(&preply, out.data, sizeof(preply));
    assert(preply.result == 0 && preply.stored_bytes == 8);
    assert(preply.speaking == 0);
    assert(speech_module_state()->speaking == 0);
    rc1_assert_no_reply();

    msg = rc1_request(402);
    msg.type = MSG_NOTIFY;
    memcpy(msg.data, "nope", sizeof("nope"));
    msg.size = sizeof("nope");
    assert(speech_handle_message(&msg) == -1);
    rc1_assert_no_reply();

    printf("test_reply_correlation: OK\n");
    return 0;
}

/* reply-corr-2 suite (sensors/agency/body-memory) */
/* Reply correlation: sensors/agency/body-memory command handlers
 * answer every well-formed local MSG_REQUEST with exactly one
 * MSG_RESPONSE ProtoReplyMsg echoing the correlation id
 * (Message.user_data), op, and result; query replies carry the
 * observable, abstentions carry none. Malformed or remote-origin
 * requests get no reply (fail closed). */

/* autonomous.c cognition stubs (test_agency_handlers precedent). */
Cognition* cognition_module_state(void) { return NULL; }
void cognition_perceive(Cognition* c, const char* i) { (void)c; (void)i; }
void cognition_cycle(Cognition* c) { (void)c; }

static int tester_port;
static uintptr_t next_corr = 1000;

static Message request(const void* payload, size_t size) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    msg.type = MSG_REQUEST;
    msg.size = size;
    msg.from_port = tester_port;
    msg.user_data = next_corr;
    memcpy(msg.data, payload, size);
    return msg;
}

/* Exactly one correlated reply for the last request. */
static ProtoReplyMsg take_reply(int32_t op, int32_t result) {
    Message reply;
    assert(port_receive(get_port_manager(), tester_port, &reply) == 0);
    assert(reply.type == MSG_RESPONSE);
    assert(reply.user_data == next_corr);
    assert(reply.size == sizeof(ProtoReplyMsg));
    ProtoReplyMsg frame;
    memcpy(&frame, reply.data, sizeof(frame));
    assert(frame.magic == PROTO_REPLY_MAGIC);
    assert(frame.op == op);
    assert(frame.result == result);
    next_corr++;
    /* No second reply queued. */
    assert(port_available(get_port_manager(), tester_port) == 0);
    return frame;
}

static void expect_no_reply(void) {
    assert(port_available(get_port_manager(), tester_port) == 0);
    next_corr++;
}

static float fake_read(void* ctx) { (void)ctx; return 0.42f; }

static int rc2_main(void) {
    PortManager* pm = get_port_manager();
    /* rc1_main already initialized the shared port manager;
     * destroy it before re-initializing so its wait handles are
     * freed instead of leaked (LeakSanitizer). */
    port_manager_destroy(pm);
    port_manager_init(pm);
    tester_port = port_create(pm, "reply_tester");
    assert(tester_port >= 0);
    const char* modules[] = {"sensors", "planning", "evaluator", "autonomous",
        "drive", "aspirations", "semantic_memory", "consolidation", "recall",
        "history", "notes", "brain", "vitals"};
    for (size_t i = 0; i < sizeof(modules) / sizeof(modules[0]); i++)
        assert(port_create(pm, modules[i]) >= 0);

    /* sensors: SAMPLE_ALL replies accepted count; unknown id abstains. */
    accumulators_init(accumulators_module_state());
    sensors_init(sensors_module_state());
    assert(sensor_register("fake", 200, fake_read, NULL) == AGI_OK);
    SensorsCommand sc = {0};
    sc.magic = SENSORS_COMMAND_MAGIC; sc.op = SENSORS_OP_SAMPLE_ALL;
    Message m = request(&sc, sizeof(sc));
    assert(sensors_handle_message(&m) == 0);
    ProtoReplyMsg r = take_reply(SENSORS_OP_SAMPLE_ALL, 0);
    assert(r.value_i >= 1);
    sc.op = SENSORS_OP_SAMPLE_ONE; sc.sensor_id = 9999;
    m = request(&sc, sizeof(sc));
    assert(sensors_handle_message(&m) == -1);
    r = take_reply(SENSORS_OP_SAMPLE_ONE, -1);
    assert(r.value_i == 0 && r.text[0] == '\0');
    sc.magic = 0; m = request(&sc, sizeof(sc));
    assert(sensors_handle_message(&m) == -1);
    expect_no_reply();  /* malformed: no reply */

    /* planning: create/next carry index + text; cancel replies. */
    planning_init();
    PlanningCmdMsg pc = {0};
    pc.magic = PLANNING_CMD_MAGIC; pc.op = PLANNING_CMD_CREATE;
    strcpy(pc.target_word, "truth");
    m = request(&pc, sizeof(pc));
    assert(planning_handle_message(&m) == 0);
    r = take_reply(PLANNING_CMD_CREATE, 0);
    assert(r.value_i == 0 && strcmp(r.text, "truth") == 0);
    pc.op = PLANNING_CMD_NEXT; pc.target_word[0] = '\0';
    m = request(&pc, sizeof(pc));
    assert(planning_handle_message(&m) == 0);
    r = take_reply(PLANNING_CMD_NEXT, 0);
    assert(r.text[0] != '\0');
    pc.op = PLANNING_CMD_CANCEL; pc.plan_idx = 0;
    m = request(&pc, sizeof(pc)); m.is_remote = 1;
    assert(planning_handle_message(&m) == -1);
    expect_no_reply();  /* remote: no reply, plan untouched */

    /* evaluator: score abstains with no fabricated value, then scores. */
    evaluator_init(evaluator_module_state());
    EvaluatorCmdMsg ec = {0};
    ec.magic = EVALUATOR_CMD_MAGIC; ec.op = EVALUATOR_CMD_SCORE;
    m = request(&ec, sizeof(ec));
    assert(evaluator_handle_message(&m) == -1);
    r = take_reply(EVALUATOR_CMD_SCORE, -1);
    assert(r.value_f == 0);
    ec.op = EVALUATOR_CMD_SET; strcpy(ec.name, "accuracy");
    ec.value = 0.8f; ec.weight = 1.0f;
    m = request(&ec, sizeof(ec));
    assert(evaluator_handle_message(&m) == 0);
    r = take_reply(EVALUATOR_CMD_SET, 0);
    assert(strcmp(r.text, "accuracy") == 0);
    ec.op = EVALUATOR_CMD_SCORE;
    m = request(&ec, sizeof(ec));
    assert(evaluator_handle_message(&m) == 0);
    r = take_reply(EVALUATOR_CMD_SCORE, 0);
    assert(fabs(r.value_f - 0.8) < 0.001);

    /* autonomous + aspirations + drive. */
    autonomous_init(autonomous_module_state());
    AutonomousCmdMsg ac = {0};
    ac.magic = AUTONOMOUS_CMD_MAGIC; ac.op = AUTONOMOUS_CMD_ADD_FILE;
    strcpy(ac.filename, "notes.txt");
    m = request(&ac, sizeof(ac));
    assert(autonomous_handle_message(&m) == 0);
    r = take_reply(AUTONOMOUS_CMD_ADD_FILE, 0);
    assert(strcmp(r.text, "notes.txt") == 0);

    aspirations_init(aspirations_module_state());
    AspirationsCmdMsg asp = {0};
    asp.magic = ASPIRATIONS_CMD_MAGIC; asp.op = ASPIRATIONS_CMD_ADD;
    strcpy(asp.goal, "finish AGI");
    m = request(&asp, sizeof(asp));
    assert(aspirations_handle_message(&m) == 0);
    r = take_reply(ASPIRATIONS_CMD_ADD, 0);
    assert(r.value_i == 1);

    drive_init(drive_module_state());
    DriveReportMsg dr = {0};
    dr.type = APPETITE_CURIOSITY; strcpy(dr.name, "curiosity");
    dr.current = 0.2f; dr.target = 0.8f; dr.threshold = 0.5f;
    dr.decay = 0.1f; dr.active = 1;
    memset(&m, 0, sizeof(m)); m.type = MSG_NOTIFY; m.size = sizeof(dr);
    memcpy(m.data, &dr, sizeof(dr));
    assert(drive_handle_message(&m) == 0);
    DriveCmdMsg dc = {0};
    dc.magic = DRIVE_CMD_MAGIC; dc.op = DRIVE_CMD_UPDATE;
    dc.type = APPETITE_CURIOSITY; dc.value = 0.9f;
    m = request(&dc, sizeof(dc));
    assert(drive_handle_message(&m) == 0);
    r = take_reply(DRIVE_CMD_UPDATE, 0);
    assert(fabs(r.value_f - 0.9) < 0.001);

    /* semantic_memory: relation + find carry text; unknown abstains. */
    semantic_memory_init(semantic_memory_module_state());
    SemanticMemoryCmdMsg sm = {0};
    sm.magic = SEMANTIC_MEMORY_CMD_MAGIC;
    sm.op = SEMANTIC_MEMORY_CMD_ADD_RELATION;
    strcpy(sm.from, "kettle"); strcpy(sm.relation, "heats");
    strcpy(sm.to, "water"); sm.strength = 0.9f;
    m = request(&sm, sizeof(sm));
    assert(semantic_memory_handle_message(&m) == 0);
    r = take_reply(SEMANTIC_MEMORY_CMD_ADD_RELATION, 0);
    assert(strcmp(r.text, "water") == 0);
    SemanticConceptMsg concept = {0};
    strcpy(concept.concept, "kettle"); strcpy(concept.category, "appliance");
    concept.confidence = 0.8f;
    memset(&m, 0, sizeof(m)); m.type = MSG_NOTIFY;
    m.size = sizeof(concept); memcpy(m.data, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == 0);
    memset(&sm, 0, sizeof(sm));
    sm.magic = SEMANTIC_MEMORY_CMD_MAGIC;
    sm.op = SEMANTIC_MEMORY_CMD_FIND_CONCEPT; strcpy(sm.from, "kettle");
    m = request(&sm, sizeof(sm));
    assert(semantic_memory_handle_message(&m) == 0);
    r = take_reply(SEMANTIC_MEMORY_CMD_FIND_CONCEPT, 0);
    assert(strcmp(r.text, "kettle") == 0);

    /* consolidation + recall: counts/accuracy in reply. */
    consolidation_init(consolidation_module_state());
    ConsolidationCmdMsg cc = {CONSOLIDATION_CMD_MAGIC, CONSOLIDATION_CMD_EVENT};
    m = request(&cc, sizeof(cc));
    assert(consolidation_handle_message(&m) == 0);
    r = take_reply(CONSOLIDATION_CMD_EVENT, 0);
    assert(r.value_i == 1);

    recall_init(recall_module_state());
    RecallCmdMsg rc = {RECALL_CMD_MAGIC, RECALL_CMD_ACCURACY, 0};
    m = request(&rc, sizeof(rc));
    assert(recall_handle_message(&m) == -1);  /* abstain before attempts */
    r = take_reply(RECALL_CMD_ACCURACY, -1);
    assert(r.value_f == 0);
    rc.op = RECALL_CMD_LOG; rc.success = 1;
    m = request(&rc, sizeof(rc));
    assert(recall_handle_message(&m) == 0);
    (void)take_reply(RECALL_CMD_LOG, 0);
    rc.op = RECALL_CMD_ACCURACY;
    m = request(&rc, sizeof(rc));
    assert(recall_handle_message(&m) == 0);
    r = take_reply(RECALL_CMD_ACCURACY, 0);
    assert(r.value_i == 1 && r.value_f > 0);

    /* history + notes: search/latest text in reply. */
    history_init(history_module_state());
    HistoryCmdMsg hc = {0};
    hc.magic = HISTORY_CMD_MAGIC; hc.op = HISTORY_CMD_RECORD;
    hc.type = EVENT_LEARNED; hc.value = 0.7f; hc.source_module = 1;
    strcpy(hc.text, "kettle heats water");
    m = request(&hc, sizeof(hc));
    assert(history_handle_message(&m) == 0);
    (void)take_reply(HISTORY_CMD_RECORD, 0);
    hc.op = HISTORY_CMD_SEARCH;
    memset(hc.text, 0, sizeof(hc.text)); strcpy(hc.text, "kettle");
    m = request(&hc, sizeof(hc));
    assert(history_handle_message(&m) == 0);
    r = take_reply(HISTORY_CMD_SEARCH, 0);
    assert(strstr(r.text, "kettle") != NULL);

    notes_init(notes_module_state());
    NotesCmdMsg nc = {0};
    nc.magic = NOTES_CMD_MAGIC; nc.op = NOTES_CMD_LATEST;
    m = request(&nc, sizeof(nc));
    assert(notes_handle_message(&m) == -1);
    r = take_reply(NOTES_CMD_LATEST, -1);
    assert(r.text[0] == '\0');
    nc.op = NOTES_CMD_ADD; nc.importance = 0.5f;
    strcpy(nc.text, "remember the kettle");
    m = request(&nc, sizeof(nc));
    assert(notes_handle_message(&m) == 0);
    (void)take_reply(NOTES_CMD_ADD, 0);
    nc.op = NOTES_CMD_LATEST;
    m = request(&nc, sizeof(nc));
    assert(notes_handle_message(&m) == 0);
    r = take_reply(NOTES_CMD_LATEST, 0);
    assert(strcmp(r.text, "remember the kettle") == 0);

    /* brain + vitals: active region / health score in reply. */
    brain_init(brain_module_state());
    BrainCmdMsg bc = {0};
    bc.magic = BRAIN_CMD_MAGIC; bc.op = BRAIN_CMD_ACTIVATE;
    strcpy(bc.name, "planning");
    m = request(&bc, sizeof(bc));
    assert(brain_handle_message(&m) == 0);
    (void)take_reply(BRAIN_CMD_ACTIVATE, 0);
    bc.op = BRAIN_CMD_ACTIVE;
    m = request(&bc, sizeof(bc));
    assert(brain_handle_message(&m) == 0);
    r = take_reply(BRAIN_CMD_ACTIVE, 0);
    assert(strcmp(r.text, "planning") == 0);

    vitals_init(vitals_module_state());
    VitalsCmdMsg vc = {0};
    vc.magic = VITALS_CMD_MAGIC; vc.op = VITALS_CMD_SCORE;
    m = request(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == -1);  /* unavailable until report */
    r = take_reply(VITALS_CMD_SCORE, -1);
    assert(r.value_f == 0);
    vc.op = VITALS_CMD_REPORT;
    vc.cpu_load = 0.2f; vc.memory_usage = 0.4f;
    vc.temperature = 0.6f; vc.uptime_hours = 3.0f;
    m = request(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == 0);
    (void)take_reply(VITALS_CMD_REPORT, 0);
    vc.op = VITALS_CMD_SCORE;
    m = request(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == 0);
    r = take_reply(VITALS_CMD_SCORE, 0);
    assert(isfinite(r.value_f));

    port_manager_destroy(pm);
    printf("test_reply_correlation: OK\n");
    return 0;
}

int main(void) {
    if (rc1_main() != 0) return 1;
    return rc2_main();
}
