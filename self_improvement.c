#include "self_improvement_proposal.h"
#include "memory_safety.h"
#include "module.h"
#include <math.h>
#include <string.h>

static SelfImprovementProposalState state = {0};

static SelfImprovementProposal* find_proposal(SelfImprovementProposalState* sp, int id) {
    if (!sp || id <= 0 || sp->proposal_count < 0 ||
        sp->proposal_count > SELF_IMPROVEMENT_MAX_PROPOSALS) return NULL;
    for (int i = 0; i < sp->proposal_count; i++) {
        if (sp->proposals[i].id == id) return &sp->proposals[i];
    }
    return NULL;
}

static int valid_text(const char* value, size_t size) {
    return value && value[0] != '\0' && strlen(value) < size;
}

static int valid_field(const char* field, size_t size,
                       int allow_empty) {
    size_t i = 0;
    while (i < size && field[i] != '\0') i++;
    if (i == size || (i == 0 && !allow_empty)) return 0;
    for (i++; i < size; i++) {
        if (field[i] != '\0') return 0;
    }
    return 1;
}

static int valid_scores(float expected_gain, float risk) {
    return isfinite(expected_gain) && isfinite(risk) &&
           expected_gain >= 0.0f && expected_gain <= 1.0f &&
           risk >= 0.0f && risk <= 1.0f;
}

static int add_proposal(SelfImprovementProposalState* sp, int parent_id,
                        const char* target_module, const char* change_type,
                        const char* rationale, float expected_gain, float risk) {
    if (!sp ||
        !valid_text(target_module, sizeof(sp->proposals[0].target_module)) ||
        !valid_text(change_type, sizeof(sp->proposals[0].change_type)) ||
        !valid_text(rationale, sizeof(sp->proposals[0].rationale)) ||
        !valid_scores(expected_gain, risk) ||
        sp->proposal_count < 0 || sp->proposal_count >= SELF_IMPROVEMENT_MAX_PROPOSALS ||
        sp->next_id <= 0) return -1;

    SelfImprovementProposal* parent = NULL;
    unsigned int depth = 0;
    if (parent_id != 0) {
        parent = find_proposal(sp, parent_id);
        if (!parent || parent->status == SELF_IMPROVEMENT_REJECTED ||
            parent->status == SELF_IMPROVEMENT_ACCEPTED ||
            parent->depth >= SELF_IMPROVEMENT_MAX_DEPTH) return -1;
        depth = parent->depth + 1;
    }

    SelfImprovementProposal* p = &sp->proposals[sp->proposal_count];
    memset(p, 0, sizeof(*p));
    p->id = sp->next_id++;
    p->parent_id = parent_id;
    p->depth = depth;
    safe_strcpy(p->target_module, target_module, sizeof(p->target_module));
    safe_strcpy(p->change_type, change_type, sizeof(p->change_type));
    safe_strcpy(p->rationale, rationale, sizeof(p->rationale));
    p->expected_gain = expected_gain;
    p->risk = risk;
    p->baseline_score = -1.0f;
    p->candidate_score = -1.0f;
    p->status = SELF_IMPROVEMENT_PENDING;
    sp->proposal_count++;
    return p->id;
}

void self_improvement_proposal_init(void* state_ptr) {
    SelfImprovementProposalState* sp = (SelfImprovementProposalState*)state_ptr;
    if (!sp) return;
    memset(sp, 0, sizeof(SelfImprovementProposalState));
    sp->next_id = 1;
}

void self_improvement_proposal_run(void* state_ptr) {
    /* Deliberately observational only: proposals do not mint reward, execute
       candidate code, or change trusted runtime state from the module loop. */
    (void)state_ptr;
}

void self_improvement_proposal_cleanup(void* state_ptr) {
    self_improvement_proposal_init(state_ptr);
}

int self_improvement_proposal_add(SelfImprovementProposalState* sp,
                                  const char* target_module, const char* change_type,
                                  const char* rationale, float expected_gain, float risk) {
    return add_proposal(sp, 0, target_module, change_type, rationale, expected_gain, risk);
}

int self_improvement_proposal_add_child(SelfImprovementProposalState* sp, int parent_id,
                                        const char* target_module, const char* change_type,
                                        const char* rationale, float expected_gain, float risk) {
    if (parent_id <= 0) return -1;
    return add_proposal(sp, parent_id, target_module, change_type, rationale, expected_gain, risk);
}

const SelfImprovementProposal* self_improvement_proposal_get(const SelfImprovementProposalState* sp,
    int id) {
    if (!sp || id <= 0 || sp->proposal_count < 0 ||
        sp->proposal_count > SELF_IMPROVEMENT_MAX_PROPOSALS) return NULL;
    for (int i = 0; i < sp->proposal_count; i++) {
        if (sp->proposals[i].id == id) return &sp->proposals[i];
    }
    return NULL;
}

int self_improvement_proposal_begin(SelfImprovementProposalState* sp, int id) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_PENDING) return -1;
    p->status = SELF_IMPROVEMENT_TESTING;
    return 0;
}

int self_improvement_proposal_record_result(SelfImprovementProposalState* sp, int id,
                                             float baseline_score, float candidate_score,
                                             float minimum_gain) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_TESTING || p->result_recorded ||
        !isfinite(baseline_score) || !isfinite(candidate_score) ||
        !isfinite(minimum_gain) || minimum_gain < 0.0f ||
        !isfinite(baseline_score + minimum_gain)) return -1;
    p->baseline_score = baseline_score;
    p->candidate_score = candidate_score;
    p->result_recorded = 1;
    p->status = candidate_score >= baseline_score + minimum_gain
        ? SELF_IMPROVEMENT_VALIDATED : SELF_IMPROVEMENT_REJECTED;
    return p->status == SELF_IMPROVEMENT_VALIDATED ? 1 : 0;
}

int self_improvement_proposal_request_promotion(SelfImprovementProposalState* sp, int id) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_VALIDATED || !p->result_recorded) return -1;
    p->status = SELF_IMPROVEMENT_PROMOTION_PENDING;
    return 0;
}

int self_improvement_proposal_approve(SelfImprovementProposalState* sp, int id,
    int approval_granted) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p || p->status != SELF_IMPROVEMENT_PROMOTION_PENDING || approval_granted != 1) return -1;
    p->status = SELF_IMPROVEMENT_ACCEPTED;
    return 0;
}

int self_improvement_proposal_set_status(SelfImprovementProposalState* sp, int id,
                                          SelfImprovementStatus status) {
    SelfImprovementProposal* p = find_proposal(sp, id);
    if (!p) return -1;
    if (status == SELF_IMPROVEMENT_TESTING && p->status == SELF_IMPROVEMENT_PENDING)
        return self_improvement_proposal_begin(sp, id);
    if (status == SELF_IMPROVEMENT_REJECTED &&
        p->status != SELF_IMPROVEMENT_ACCEPTED &&
        p->status != SELF_IMPROVEMENT_REJECTED) {
        p->status = SELF_IMPROVEMENT_REJECTED;
        return 0;
    }
    /* VALIDATED, PROMOTION_PENDING, and ACCEPTED have dedicated gated APIs. */
    return -1;
}

const SelfImprovementProposal* self_improvement_proposal_latest(SelfImprovementProposalState* sp) {
    if (!sp || sp->proposal_count <= 0
        || sp->proposal_count > SELF_IMPROVEMENT_MAX_PROPOSALS) return NULL;
    return &sp->proposals[sp->proposal_count - 1];
}

static int count_children_recursive(const SelfImprovementProposalState* sp, int parent_id,
                                    unsigned int depth) {
    if (!sp || depth > SELF_IMPROVEMENT_MAX_DEPTH) return 0;
    int total = 0;
    for (int i = 0; i < sp->proposal_count; i++) {
        if (sp->proposals[i].parent_id == parent_id) {
            total++;
            total += count_children_recursive(sp, sp->proposals[i].id, depth + 1);
        }
    }
    return total;
}

int self_improvement_proposal_descendant_count(const SelfImprovementProposalState* sp, int id) {
    if (!self_improvement_proposal_get(sp, id)) return -1;
    return count_children_recursive(sp, id, 0);
}


static int self_improvement_handle_command(const Message* msg) {
    if (!msg || msg->is_remote || msg->size != sizeof(SelfImprovementCmdMsg)) return -1;
    SelfImprovementCmdMsg p; memcpy(&p, msg->data, sizeof(p));
    if (p.magic != SELF_IMPROVEMENT_CMD_MAGIC) return -1;
    if (p.op == SELF_IMPROVEMENT_CMD_ADD) {
        if (!valid_field(p.target_module,sizeof(p.target_module),0) || !valid_field(p.change_type,
            sizeof(p.change_type),0) || !valid_field(p.rationale,sizeof(p.rationale),0)) return -1;
        return self_improvement_proposal_add(&state,p.target_module,p.change_type,
            p.rationale,p.expected_gain,p.risk) > 0 ? 0 : -1;
    }
    if (p.op == SELF_IMPROVEMENT_CMD_BEGIN) return self_improvement_proposal_begin(&state,p.id);
    if (p.op == SELF_IMPROVEMENT_CMD_RECORD_RESULT) {
        int r = self_improvement_proposal_record_result(&state,p.id,p.baseline_score,
            p.candidate_score,p.minimum_gain);
        return r >= 0 ? 0 : -1; /* validated or rejected both recorded exactly */
    }
    if (p.op == SELF_IMPROVEMENT_CMD_QUERY) return self_improvement_proposal_get(&state,
        p.id) ? 0 : -1;
    return -1;
}
int self_improvement_proposal_handle_message(const Message* msg) {
    if (msg && msg->type == MSG_REQUEST) return self_improvement_handle_command(msg);
    if (!msg || msg->type != MSG_NOTIFY ||
        msg->size != sizeof(SelfImprovementProposalReportMsg)) {
        return -1;
    }
    SelfImprovementProposalReportMsg payload;
    memcpy(&payload, msg->data, sizeof(payload));
    int totals_only = payload.target_module[0] == '\0';
    if (!valid_field(payload.target_module,
                     sizeof(payload.target_module), 1) ||
        !valid_field(payload.change_type,
                     sizeof(payload.change_type), totals_only) ||
        !valid_field(payload.rationale,
                     sizeof(payload.rationale), totals_only) ||
        state.proposal_count < 0 ||
        state.proposal_count > SELF_IMPROVEMENT_MAX_PROPOSALS ||
        state.next_id <= 0) {
        return -1;
    }
    if (totals_only) {
        if (payload.change_type[0] != '\0' ||
            payload.rationale[0] != '\0' ||
            payload.expected_gain != -1.0f ||
            payload.risk != -1.0f ||
            payload.baseline_score != -1.0f ||
            payload.candidate_score != -1.0f ||
            payload.parent_id != 0 ||
            payload.status != SELF_IMPROVEMENT_PENDING ||
            payload.result_recorded != 0 ||
            payload.proposal_count != state.proposal_count ||
            payload.next_id != state.next_id) {
            return -1;
        }
        return 0;
    }
    if (payload.status != SELF_IMPROVEMENT_PENDING ||
        payload.result_recorded != 0 ||
        payload.baseline_score != -1.0f ||
        payload.candidate_score != -1.0f ||
        payload.parent_id < 0 ||
        payload.proposal_count != state.proposal_count + 1 ||
        payload.next_id != state.next_id + 1) {
        return -1;
    }
    /* add_proposal re-validates text, scores, parent, depth,
     * and capacity before mutating; payload text is already
     * message-bounded inside the stored field sizes. */
    int id = add_proposal(&state, payload.parent_id,
                          payload.target_module,
                          payload.change_type, payload.rationale,
                          payload.expected_gain, payload.risk);
    return id > 0 ? 0 : -1;
}

SelfImprovementProposalState* self_improvement_proposal_module_state(void) {
    return &state;
}

Module* self_improvement_proposal_module(void) {
    static Module m = {0};
    if (!m.name[0]) {
        module_create(&m, "self_improvement_proposal", &state, self_improvement_proposal_init,
            self_improvement_proposal_run, self_improvement_proposal_cleanup);
    }
    return &m;
}
