/* Handler tranche 4: body/memory MSG_REQUEST commands invoke real
 * APIs, fail-closed; MSG_NOTIFY retained. */
#include "semantic_memory.h"
#include "consolidation.h"
#include "recall.h"
#include "history.h"
#include "notes.h"
#include "brain.h"
#include "vitals.h"
#include "knowledge_graph.h"
#include "port.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Message cmd_msg(const void* p, size_t n) {
    Message m; memset(&m, 0, sizeof(m));
    m.type = MSG_REQUEST; m.from_port = -1; m.size = n;
    memcpy(m.data, p, n); return m;
}

int main(void) {
    Message m;
    /* semantic_memory: relation PROPOSED-only + find. */
    semantic_memory_init(semantic_memory_module_state());
    SemanticMemoryCmdMsg sm = {0};
    sm.magic = SEMANTIC_MEMORY_CMD_MAGIC;
    sm.op = SEMANTIC_MEMORY_CMD_ADD_RELATION;
    strcpy(sm.from, "kettle"); strcpy(sm.relation, "heats");
    strcpy(sm.to, "water"); sm.strength = 0.9f;
    m = cmd_msg(&sm, sizeof(sm));
    assert(semantic_memory_handle_message(&m) == 0);
    assert(semantic_memory_module_state()->relation_count == 1);
    sm.strength = NAN; m = cmd_msg(&sm, sizeof(sm));
    assert(semantic_memory_handle_message(&m) == -1);
    assert(semantic_memory_module_state()->relation_count == 1);
    SemanticConceptMsg concept = {0};
    strcpy(concept.concept, "kettle"); strcpy(concept.category, "appliance");
    concept.confidence = 0.8f;
    memset(&m, 0, sizeof(m)); m.type = MSG_NOTIFY;
    m.size = sizeof(concept); memcpy(m.data, &concept, sizeof(concept));
    assert(semantic_memory_handle_message(&m) == 0);
    memset(&sm, 0, sizeof(sm));
    sm.magic = SEMANTIC_MEMORY_CMD_MAGIC;
    sm.op = SEMANTIC_MEMORY_CMD_FIND_CONCEPT; strcpy(sm.from, "kettle");
    m = cmd_msg(&sm, sizeof(sm));
    assert(semantic_memory_handle_message(&m) == 0);
    memset(sm.from,0,sizeof(sm.from)); strcpy(sm.from, "unknown-thing"); m = cmd_msg(&sm, sizeof(sm));
    assert(semantic_memory_handle_message(&m) == -1);
    sm.magic = 0; m = cmd_msg(&sm, sizeof(sm));
    assert(semantic_memory_handle_message(&m) == -1);

    /* consolidation: event + run. */
    consolidation_init(consolidation_module_state());
    ConsolidationCmdMsg cc = {CONSOLIDATION_CMD_MAGIC, CONSOLIDATION_CMD_EVENT};
    m = cmd_msg(&cc, sizeof(cc));
    assert(consolidation_handle_message(&m) == 0);
    assert(consolidation_module_state()->events_since_last == 1);
    cc.op = CONSOLIDATION_CMD_RUN; m = cmd_msg(&cc, sizeof(cc));
    assert(consolidation_handle_message(&m) == 0);
    assert(consolidation_module_state()->events_since_last == 2);
    cc.op = 99; m = cmd_msg(&cc, sizeof(cc));
    assert(consolidation_handle_message(&m) == -1);
    assert(consolidation_module_state()->events_since_last == 2);

    /* recall: accuracy abstains before attempts. */
    recall_init(recall_module_state());
    RecallCmdMsg rc = {RECALL_CMD_MAGIC, RECALL_CMD_ACCURACY, 0};
    m = cmd_msg(&rc, sizeof(rc));
    assert(recall_handle_message(&m) == -1);
    rc.op = RECALL_CMD_LOG; rc.success = 2; m = cmd_msg(&rc, sizeof(rc));
    assert(recall_handle_message(&m) == -1);
    assert(recall_module_state()->memory_count == 0);
    rc.success = 1; m = cmd_msg(&rc, sizeof(rc));
    assert(recall_handle_message(&m) == 0);
    rc.op = RECALL_CMD_ACCURACY; m = cmd_msg(&rc, sizeof(rc));
    assert(recall_handle_message(&m) == 0);

    /* history: record/search/significance. */
    history_init(history_module_state());
    HistoryCmdMsg hc = {0};
    hc.magic = HISTORY_CMD_MAGIC; hc.op = HISTORY_CMD_SEARCH;
    strcpy(hc.text, "kettle"); m = cmd_msg(&hc, sizeof(hc));
    assert(history_handle_message(&m) == -1);
    hc.op = HISTORY_CMD_RECORD; hc.type = EVENT_LEARNED;
    hc.value = 0.7f; hc.source_module = 1;
    strcpy(hc.text, "kettle heats water"); m = cmd_msg(&hc, sizeof(hc));
    assert(history_handle_message(&m) == 0);
    assert(history_module_state()->event_count == 1);
    hc.op = HISTORY_CMD_SEARCH; memset(hc.text,0,sizeof(hc.text)); strcpy(hc.text, "kettle");
    m = cmd_msg(&hc, sizeof(hc));
    assert(history_handle_message(&m) == 0);
    hc.op = HISTORY_CMD_SIGNIFICANCE; m = cmd_msg(&hc, sizeof(hc));
    assert(history_handle_message(&m) == 0);
    hc.op = HISTORY_CMD_RECORD; hc.type = 99;
    memset(hc.text,0,sizeof(hc.text)); strcpy(hc.text, "bad"); m = cmd_msg(&hc, sizeof(hc));
    assert(history_handle_message(&m) == -1);
    assert(history_module_state()->event_count == 1);

    /* notes: add/tag/latest. */
    notes_init(notes_module_state());
    NotesCmdMsg nc = {0};
    nc.magic = NOTES_CMD_MAGIC; nc.op = NOTES_CMD_LATEST;
    m = cmd_msg(&nc, sizeof(nc));
    assert(notes_handle_message(&m) == -1);
    nc.op = NOTES_CMD_ADD; nc.importance = 0.5f;
    strcpy(nc.text, "remember the kettle"); m = cmd_msg(&nc, sizeof(nc));
    assert(notes_handle_message(&m) == 0);
    assert(notes_module_state()->note_count == 1);
    nc.op = NOTES_CMD_TAG; memset(nc.text,0,sizeof(nc.text)); strcpy(nc.text, "kitchen");
    m = cmd_msg(&nc, sizeof(nc));
    assert(notes_handle_message(&m) == 0);
    assert(notes_handle_message(&m) == -1); /* duplicate tag */
    nc.op = NOTES_CMD_LATEST; m = cmd_msg(&nc, sizeof(nc));
    assert(notes_handle_message(&m) == 0);

    /* brain: activate/connect/active, negative index rejected. */
    brain_init(brain_module_state());
    BrainCmdMsg bc = {0};
    bc.magic = BRAIN_CMD_MAGIC; bc.op = BRAIN_CMD_CONNECT;
    bc.from = -1; bc.to = 1; bc.strength = 0.5f;
    int conns = brain_module_state()->connection_count;
    m = cmd_msg(&bc, sizeof(bc));
    assert(brain_handle_message(&m) == -1);
    assert(brain_module_state()->connection_count == conns);
    bc.from = 0; bc.to = 2; m = cmd_msg(&bc, sizeof(bc));
    assert(brain_handle_message(&m) == 0);
    assert(brain_module_state()->connection_count == conns + 1);
    bc.op = BRAIN_CMD_ACTIVATE; strcpy(bc.name, "planning");
    m = cmd_msg(&bc, sizeof(bc));
    assert(brain_handle_message(&m) == 0);
    memset(bc.name,0,sizeof(bc.name)); strcpy(bc.name, "nope"); m = cmd_msg(&bc, sizeof(bc));
    assert(brain_handle_message(&m) == -1);
    bc.op = BRAIN_CMD_ACTIVE; m = cmd_msg(&bc, sizeof(bc));
    assert(brain_handle_message(&m) == 0);

    /* vitals: score unavailable until report; error/recovery count. */
    vitals_init(vitals_module_state());
    VitalsCmdMsg vc = {0};
    vc.magic = VITALS_CMD_MAGIC; vc.op = VITALS_CMD_SCORE;
    m = cmd_msg(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == -1);
    vc.op = VITALS_CMD_REPORT;
    vc.cpu_load = 0.2f; vc.memory_usage = 0.4f;
    vc.temperature = 0.6f; vc.uptime_hours = 3.0f;
    m = cmd_msg(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == 0);
    vc.op = VITALS_CMD_SCORE; m = cmd_msg(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == 0);
    vc.op = VITALS_CMD_ERROR; m = cmd_msg(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == 0);
    vc.op = VITALS_CMD_RECOVERY; m = cmd_msg(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == 0);
    assert(vitals_module_state()->error_count == 1);
    assert(vitals_module_state()->recovery_count == 1);
    vc.op = VITALS_CMD_REPORT; vc.cpu_load = NAN;
    m = cmd_msg(&vc, sizeof(vc));
    assert(vitals_handle_message(&m) == -1);
    assert(vitals_module_state()->cpu_load == 0.2f);

    printf("test_body_memory_handlers: OK\n");
    return 0;
}
