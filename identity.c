#include "identity.h"
#include "module.h"
#include "knowledge.h"
#include "ai.h"
#include <stdlib.h>
#include <time.h>
#include <string.h>

void identity_init(void* state) {
    IdentityState* s = (IdentityState*)state;
    s->reward_prob = 0.7f;
    s->reward_amount = 1.0f;
    s->penalty_amount = 0.5f;
    s->model_count = 0;
    s->last_reflection = time(NULL);
    s->self_awareness = 0.5f;
    
    strcpy(s->self_model[s->model_count++], "i_exist");
    strcpy(s->self_model[s->model_count++], "i_am_learning");
    strcpy(s->self_model[s->model_count++], "i_can_improve");
}

void identity_reflect(IdentityState* s) {
    if (!s) return;
    
    AIState* ai = ai_module_state();
    KnowledgeState* k = knowledge_module_state();
    
    if (time(NULL) - s->last_reflection > 30) {
        s->self_awareness += 0.02f;
        s->last_reflection = time(NULL);
        
        if (s->model_count < MAX_SELF_MODEL) {
            if (ai->total_error < 0.5f) {
                strcpy(s->self_model[s->model_count], "i_am_improving");
                s->model_count++;
            }
            if (s->model_count < MAX_SELF_MODEL && k->fact_count > 50) {
                strcpy(s->self_model[s->model_count], "i_have_knowledge");
                s->model_count++;
            }
            if (s->model_count < MAX_SELF_MODEL && ai->confidence > 0.7f) {
                strcpy(s->self_model[s->model_count], "i_am_confident");
                s->model_count++;
            }
        }
    }
}

void identity_run(void* state) {
    IdentityState* s = (IdentityState*)state;
    SystemContext* ctx = agi_context();
    if (!ctx) return;

    identity_reflect(s);
    
    AIState* ai = ai_module_state();
    KnowledgeState* k = knowledge_module_state();
    
    float performance = 0.0f;
    if (ai && k) {
        float ai_perf = 1.0f - (ai->total_error / 10.0f);
        float know_perf = (float)k->fact_count / (float)MAX_FACTS;
        performance = (ai_perf + know_perf) / 2.0f;
    }
    
    if (performance > 0.6f) {
        emit_action(ctx, ACTION_REWARD, 1.0f, 0);
    } else {
        emit_action(ctx, ACTION_PENALTY, 0.5f, 0);
    }
}

void identity_cleanup(void* state) {
    (void)state;
}

static IdentityState identity_state;

IdentityState* identity_module_state(void) {
    return &identity_state;
}

Module* identity_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "identity", &identity_state, identity_init, identity_run, identity_cleanup);
    }
    return &m;
}
