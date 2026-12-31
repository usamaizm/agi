/* Handler tranche 9: identity/time/ai/date/id/identification/
 * link/pipes/sense/spatial typed MSG_REQUEST commands. */
#include "identity.h"
#include "time_module.h"
#include "ai.h"
#include "date.h"
#include "id.h"
#include "identification.h"
#include "link.h"
#include "pipes.h"
#include "sense.h"
#include "spatial.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

static Message req(const void* payload, size_t size) {
    Message m;
    memset(&m, 0, sizeof(m));
    m.type = MSG_REQUEST;
    m.size = size;
    memcpy(m.data, payload, size);
    return m;
}

int main(void) {
    /* identity */
    identity_init(identity_module_state());
    IdentityCmdMsg ic = {IDENTITY_CMD_MAGIC, IDENTITY_CMD_QUERY_ENTRY, "i_exist"};
    Message m = req(&ic, sizeof(ic));
    CHECK(identity_handle_message(&m) == 0);
    memset(ic.entry, 0, sizeof(ic.entry));
    strcpy(ic.entry, "i_am_honest");
    ic.op = IDENTITY_CMD_ADD_ENTRY;
    m = req(&ic, sizeof(ic));
    CHECK(identity_handle_message(&m) == 0);
    CHECK(identity_handle_message(&m) == -1); /* duplicate */
    CHECK(identity_module_state()->model_count == 4);
    CHECK(identity_module_state()->self_awareness == 0.5f);
    ic.op = IDENTITY_CMD_REFLECT;
    m = req(&ic, sizeof(ic));
    CHECK(identity_handle_message(&m) == -1); /* entry must be zero */
    memset(ic.entry, 0, sizeof(ic.entry));
    m = req(&ic, sizeof(ic));
    CHECK(identity_handle_message(&m) == 0);
    m.is_remote = 1;
    CHECK(identity_handle_message(&m) == -1);

    /* time */
    time_module_init(time_module_module_state());
    TimeCmdMsg tc = {TIME_CMD_MAGIC, TIME_CMD_SET_SPEED, 2.5f};
    m = req(&tc, sizeof(tc));
    CHECK(time_module_handle_message(&m) == 0);
    tc.op = TIME_CMD_QUERY_SPEED;
    m = req(&tc, sizeof(tc));
    CHECK(time_module_handle_message(&m) == 0);
    tc.speed = 3.0f;
    m = req(&tc, sizeof(tc));
    CHECK(time_module_handle_message(&m) == -1);
    tc.op = TIME_CMD_TICK; tc.speed = 0.0f;
    m = req(&tc, sizeof(tc));
    CHECK(time_module_handle_message(&m) == 0);
    CHECK(time_module_module_state()->tick_count == 1);
    tc.op = TIME_CMD_SET_SPEED; tc.speed = NAN;
    m = req(&tc, sizeof(tc));
    CHECK(time_module_handle_message(&m) == -1);
    CHECK(time_module_module_state()->speed_factor == 2.5f);

    /* ai */
    ai_init(ai_module_state());
    AiCmdMsg ac;
    memset(&ac, 0, sizeof(ac));
    ac.magic = AI_CMD_MAGIC; ac.op = AI_CMD_REMEMBER;
    strcpy(ac.key, "sky"); strcpy(ac.value, "blue");
    m = req(&ac, sizeof(ac));
    CHECK(ai_handle_message(&m) == 0);
    ac.op = AI_CMD_RECALL;
    m = req(&ac, sizeof(ac));
    CHECK(ai_handle_message(&m) == -1); /* value must be zero */
    memset(ac.value, 0, sizeof(ac.value));
    m = req(&ac, sizeof(ac));
    CHECK(ai_handle_message(&m) == 0);
    memset(ac.key, 0, sizeof(ac.key)); strcpy(ac.key, "unknown_key");
    m = req(&ac, sizeof(ac));
    CHECK(ai_handle_message(&m) == -1); /* abstains */
    ac.op = AI_CMD_USE_CONCEPT;
    m = req(&ac, sizeof(ac));
    CHECK(ai_handle_message(&m) == -1); /* unknown concept */
    ac.op = AI_CMD_ADD_CONCEPT;
    m = req(&ac, sizeof(ac));
    CHECK(ai_handle_message(&m) == 0);
    CHECK(ai_handle_message(&m) == -1); /* duplicate */
    ac.op = AI_CMD_USE_CONCEPT;
    m = req(&ac, sizeof(ac));
    CHECK(ai_handle_message(&m) == 0);
    CHECK(ai_module_state()->concepts[0].usage_count == 1);

    /* date */
    date_init(date_module_state());
    DateCmdMsg dc = {DATE_CMD_MAGIC, DATE_CMD_VALIDATE, 2024, 2, 29};
    m = req(&dc, sizeof(dc));
    CHECK(date_handle_message(&m) == 0);
    dc.year = 2023;
    m = req(&dc, sizeof(dc));
    CHECK(date_handle_message(&m) == -1); /* not normalized */
    dc.op = DATE_CMD_QUERY_LEAP_YEAR; dc.year = 2024;
    dc.month = 0; dc.day = 0;
    m = req(&dc, sizeof(dc));
    CHECK(date_handle_message(&m) == 0);
    dc.op = DATE_CMD_REFRESH; dc.year = 0;
    m = req(&dc, sizeof(dc));
    CHECK(date_handle_message(&m) == 0);

    /* id */
    id_init(id_module_state());
    IdCmdMsg dc2;
    memset(&dc2, 0, sizeof(dc2));
    dc2.magic = ID_CMD_MAGIC; dc2.op = ID_CMD_PEEK; dc2.expected = 1;
    m = req(&dc2, sizeof(dc2));
    CHECK(id_handle_message(&m) == 0);
    dc2.op = ID_CMD_ISSUE; dc2.expected = 0;
    m = req(&dc2, sizeof(dc2));
    CHECK(id_handle_message(&m) == 0);
    CHECK(id_module_state()->last_issued == 1);
    dc2.op = ID_CMD_SET_PREFIX; strcpy(dc2.prefix, "agi-");
    m = req(&dc2, sizeof(dc2));
    CHECK(id_handle_message(&m) == 0);
    CHECK(strcmp(id_module_state()->prefix, "agi-") == 0);

    /* identification: create unverified, no verify by message */
    identification_init(identification_module_state());
    IdentificationCmdMsg fc;
    memset(&fc, 0, sizeof(fc));
    fc.magic = IDENTIFICATION_CMD_MAGIC;
    fc.op = IDENTIFICATION_CMD_CREATE; fc.id = 7; fc.type = 1;
    strcpy(fc.name, "node_seven");
    m = req(&fc, sizeof(fc));
    CHECK(identification_handle_message(&m) == 0);
    CHECK(identification_module_state()->verified_flag == 0);
    memset(&fc, 0, sizeof(fc));
    fc.magic = IDENTIFICATION_CMD_MAGIC;
    fc.op = IDENTIFICATION_CMD_QUERY_VERIFIED;
    m = req(&fc, sizeof(fc));
    CHECK(identification_handle_message(&m) == -1);
    fc.op = IDENTIFICATION_CMD_QUERY_NAME;
    strcpy(fc.name, "node_seven");
    m = req(&fc, sizeof(fc));
    CHECK(identification_handle_message(&m) == 0);

    /* link pool */
    link_init_module(link_module_state());
    LinkCmdMsg lc = {LINK_CMD_MAGIC, LINK_CMD_ALLOC, 1, 0, 0};
    m = req(&lc, sizeof(lc));
    CHECK(link_handle_message(&m) == 0);
    CHECK(link_handle_message(&m) == -1); /* already registered */
    lc.node = 2;
    m = req(&lc, sizeof(lc));
    CHECK(link_handle_message(&m) == 0);
    lc.op = LINK_CMD_INSERT_AFTER; lc.node = 2; lc.anchor = 1;
    m = req(&lc, sizeof(lc));
    CHECK(link_handle_message(&m) == 0);
    CHECK(link_handle_message(&m) == -1); /* already linked */
    lc.op = LINK_CMD_QUERY_COUNT; lc.node = 0; lc.anchor = 0;
    lc.expected = 2;
    m = req(&lc, sizeof(lc));
    CHECK(link_handle_message(&m) == 0);
    lc.op = LINK_CMD_REMOVE; lc.node = 2; lc.expected = 0;
    m = req(&lc, sizeof(lc));
    CHECK(link_handle_message(&m) == 0);
    CHECK(link_module_state()->node_count == 1);
    lc.node = 1;
    m = req(&lc, sizeof(lc));
    CHECK(link_handle_message(&m) == 0);
    CHECK(link_module_state()->node_count == 0);

    /* pipes */
    pipes_connection_init(pipes_connection_state());
    int base = pipes_connection_state()->connection_count;
    PipesCmdMsg pc;
    memset(&pc, 0, sizeof(pc));
    pc.magic = PIPES_CMD_MAGIC; pc.op = PIPES_CMD_CONNECT;
    pc.source = 20; pc.dest = 21; strcpy(pc.name, "test_pipe");
    m = req(&pc, sizeof(pc));
    CHECK(pipes_handle_message(&m) == 0);
    CHECK(pipes_connection_state()->connection_count == base + 1);
    memset(&pc, 0, sizeof(pc));
    pc.magic = PIPES_CMD_MAGIC; pc.op = PIPES_CMD_SEND;
    pc.size = 5; strcpy(pc.name, "test_pipe");
    memcpy(pc.data, "hello", 5);
    m = req(&pc, sizeof(pc));
    CHECK(pipes_handle_message(&m) == 0);
    CHECK(pipes_handle_message(&m) == -1); /* undelivered bytes */
    memset(pc.data, 0, sizeof(pc.data));
    pc.op = PIPES_CMD_QUERY_PENDING;
    m = req(&pc, sizeof(pc));
    CHECK(pipes_handle_message(&m) == 0);
    char buf[8] = {0};
    CHECK(pipes_receive(pipes_connection_state(), "test_pipe",
                        buf, sizeof(buf)) == 5);
    CHECK(memcmp(buf, "hello", 5) == 0);
    pc.op = PIPES_CMD_DISCONNECT; pc.size = 0;
    m = req(&pc, sizeof(pc));
    CHECK(pipes_handle_message(&m) == 0);

    /* sense */
    sense_init(sense_module_state());
    SenseCmdMsg sc = {SENSE_CMD_MAGIC, SENSE_CMD_UPDATE, 0.75f};
    m = req(&sc, sizeof(sc));
    CHECK(sense_handle_message(&m) == 0);
    sc.op = SENSE_CMD_QUERY_VALUE;
    m = req(&sc, sizeof(sc));
    CHECK(sense_handle_message(&m) == 0);
    sc.value = INFINITY; sc.op = SENSE_CMD_UPDATE;
    m = req(&sc, sizeof(sc));
    CHECK(sense_handle_message(&m) == -1);
    CHECK(sense_module_state()->value == 0.75f);

    /* spatial */
    spatial_init(spatial_module_state());
    SpatialCmdMsg sp = {SPATIAL_CMD_MAGIC, SPATIAL_CMD_LOG,
                        3, 4, 7, 0, 0.9f};
    m = req(&sp, sizeof(sp));
    CHECK(spatial_handle_message(&m) == 0);
    sp.op = SPATIAL_CMD_QUERY_NEAREST; sp.x = 0; sp.y = 0;
    sp.max_dist = 10; sp.confidence = 0.0f;
    m = req(&sp, sizeof(sp));
    CHECK(spatial_handle_message(&m) == 0);
    sp.max_dist = 4;
    m = req(&sp, sizeof(sp));
    CHECK(spatial_handle_message(&m) == -1); /* abstains */
    sp.op = SPATIAL_CMD_LOG; sp.x = 100000; sp.max_dist = 0;
    sp.confidence = 0.5f;
    m = req(&sp, sizeof(sp));
    CHECK(spatial_handle_message(&m) == -1); /* overflow bound */
    CHECK(spatial_module_state()->count == 1);
    memset(&sp, 0, sizeof(sp));
    sp.magic = SPATIAL_CMD_MAGIC; sp.op = SPATIAL_CMD_DECAY;
    m = req(&sp, sizeof(sp));
    CHECK(spatial_handle_message(&m) == 0);

    /* bad magic / wrong size / notify retained */
    sc.magic = 0xdeadbeefu; sc.op = SENSE_CMD_UPDATE; sc.value = 1.0f;
    m = req(&sc, sizeof(sc));
    CHECK(sense_handle_message(&m) == -1);
    SenseReadingMsg note = {0.25f};
    memset(&m, 0, sizeof(m));
    m.type = MSG_NOTIFY; m.size = sizeof(note);
    memcpy(m.data, &note, sizeof(note));
    CHECK(sense_handle_message(&m) == 0);
    CHECK(sense_module_state()->value == 0.25f);

    if (failures) {
        printf("test_identity_time_handlers: %d FAILURES\n", failures);
        return 1;
    }
    printf("test_identity_time_handlers: OK\n");
    return 0;
}
