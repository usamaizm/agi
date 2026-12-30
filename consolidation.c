#include "consolidation.h"
#include "protocols.h"  /* ProtoReplyMsg correlated replies */
#include "knowledge.h"
#include "ai.h"
#include "reasoning.h"
#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static ConsolidationState consolidation_state = {0};

void consolidation_init(void* state) {
    ConsolidationState* c = (ConsolidationState*)state;
    c->last_consolidation = time(NULL);
    c->events_since_last = 0;
    c->consolidation_rate = 0.5f;
}

void consolidation_run(void* state) {
    ConsolidationState* c = (ConsolidationState*)state;
    if (!c) return;

    KnowledgeState* k = knowledge_module_state();
    AIState* ai = ai_module_state();

    time_t now = time(NULL);
    c->events_since_last++;


    if (now - c->last_consolidation >= CONSOLIDATION_INTERVAL) {
        c->last_consolidation = now;


        if (k && k->fact_count >= 5) {




            if (ai && ai->concept_count > 0) {
                for (int i = 0; i < ai->concept_count && i < 5; i++) {
                    if (ai->concepts[i].usage_count > 3) {
                        ai->concepts[i].strength = 1.0f;
                    }
                }
            }
        }


        c->events_since_last = 0;


        if (k) {
            if (k->fact_count > 100) {
                c->consolidation_rate = 0.8f;
            } else if (k->fact_count < 20) {
                c->consolidation_rate = 0.3f;
            }
        }
    }

}

void consolidation_cleanup(void* state) {
    ConsolidationState* c = (ConsolidationState*)state;
    if (c) {
        printf("[Consolidation] Final rate: %.2f\n", c->consolidation_rate);
    }
}

ConsolidationState* consolidation_module_state(void) {
    return &consolidation_state;
}

Module* consolidation_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "consolidation", &consolidation_state,
                      consolidation_init, consolidation_run, consolidation_cleanup);
    }
    return &m;
}

int consolidation_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) {
        if (msg->size != sizeof(ConsolidationCmdMsg)) return -1;
        ConsolidationCmdMsg cmd; memcpy(&cmd, msg->data, sizeof(cmd));
        if (cmd.magic != CONSOLIDATION_CMD_MAGIC || msg->is_remote) return -1;
        int result = -1;
        if (cmd.op == CONSOLIDATION_CMD_EVENT) {
            if (consolidation_state.events_since_last < INT_MAX) {
                consolidation_state.events_since_last++;
                result = 0;
            }
        } else if (cmd.op == CONSOLIDATION_CMD_RUN) {
            consolidation_run(&consolidation_state);
            result = 0;
        }
        proto_reply_module("consolidation", msg, cmd.op, result,
                           consolidation_state.events_since_last, 0, NULL);
        return result;
    }
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof("event") ||
        memcmp(msg->data, "event", sizeof("event")) != 0) {
        return -1;
    }
    if (consolidation_state.events_since_last >= INT_MAX) return -1;
    consolidation_state.events_since_last++;
    return 0;
}
