#include "collaboration.h"
#include "memory_safety.h"

#include <stddef.h>
#include <string.h>

static int valid_name(const char* s) {
    size_t i;
    size_t n;
    if (!s) return 0;
    n = strlen(s);
    if (n == 0 || n >= COLLAB_NAME_MAX) return 0;
    for (i = 0; i < n; i++) {
        char ch = s[i];
        int ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                 (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' ||
                 ch == '-' || ch == '/';
        if (!ok) return 0;
    }
    return s[0] != '/' && s[n - 1] != '/';
}

static int valid_text(const char* s, size_t max) {
    size_t i;
    size_t n;
    if (!s) return 0;
    n = strlen(s);
    if (n == 0 || n >= max) return 0;
    for (i = 0; i < n; i++) {
        unsigned char ch = (unsigned char)s[i];
        if (ch < 0x20 || ch > 0x7e) return 0;
    }
    return 1;
}

static CollabAgent* find_agent(Collaboration* c, int id) {
    if (!c || id < 1 || id > c->agent_count) return NULL;
    return &c->agents[id - 1];
}

static const CollabAgent* find_agent_const(const Collaboration* c, int id) {
    if (!c || id < 1 || id > c->agent_count) return NULL;
    return &c->agents[id - 1];
}

static CollabClaim* find_claim(Collaboration* c, int id) {
    if (!c || id < 1 || id > c->claim_count) return NULL;
    return &c->claims[id - 1];
}

static const CollabClaim* find_claim_const(const Collaboration* c, int id) {
    if (!c || id < 1 || id > c->claim_count) return NULL;
    return &c->claims[id - 1];
}

static int ledger_room(const Collaboration* c) {
    return c && c->ledger_count < COLLAB_MAX_LEDGER;
}

static void ledger_append(Collaboration* c, CollabEvent event, int claim_id,
                          int agent_id, int other_agent_id) {
    CollabLedgerEntry* e = &c->ledger[c->ledger_count];
    e->seq = (long)c->ledger_count + 1;
    e->event = event;
    e->claim_id = claim_id;
    e->agent_id = agent_id;
    e->other_agent_id = other_agent_id;
    c->ledger_count++;
}

static int active_claim_count(const Collaboration* c) {
    int i;
    int n = 0;
    for (i = 0; i < c->claim_count; i++)
        if (c->claims[i].state == COLLAB_CLAIM_ACTIVE) n++;
    return n;
}

void collaboration_init(Collaboration* collab) {
    if (!collab) return;
    memset(collab, 0, sizeof(*collab));
}

int collaboration_register(Collaboration* collab, const char* name,
                           int role_mask) {
    int i;
    CollabAgent* agent;
    if (!collab || !valid_name(name)) return -1;
    if (role_mask == 0 || (role_mask & ~COLLAB_ROLE_ALL) != 0) return -1;
    if (collab->agent_count >= COLLAB_MAX_AGENTS) return -1;
    if (!ledger_room(collab)) return -1;
    for (i = 0; i < collab->agent_count; i++)
        if (strcmp(collab->agents[i].name, name) == 0) return -1;
    agent = &collab->agents[collab->agent_count];
    memset(agent, 0, sizeof(*agent));
    agent->id = collab->agent_count + 1;
    safe_strcpy(agent->name, name, sizeof(agent->name));
    agent->role_mask = role_mask;
    collab->agent_count++;
    ledger_append(collab, COLLAB_EVENT_REGISTER, 0, agent->id, 0);
    return agent->id;
}

int collaboration_claim(Collaboration* collab, int agent_id,
                        const char* lane, const char* base,
                        const char* scope, long tick) {
    CollabAgent* agent;
    CollabClaim* claim;
    int active;
    if (!collab || !valid_name(lane)) return -1;
    if (!valid_text(base, COLLAB_BASE_MAX)) return -1;
    if (!valid_text(scope, COLLAB_TEXT_MAX)) return -1;
    if (tick < 0) return -1;
    agent = find_agent(collab, agent_id);
    if (!agent || agent->active_claim_id != 0) return -1;
    if (collaboration_active_claim(collab, lane) != 0) return -1;
    if (collab->claim_count >= COLLAB_MAX_CLAIMS) return -1;
    if (!ledger_room(collab)) return -1;
    claim = &collab->claims[collab->claim_count];
    memset(claim, 0, sizeof(*claim));
    claim->id = collab->claim_count + 1;
    safe_strcpy(claim->lane, lane, sizeof(claim->lane));
    claim->owner_id = agent_id;
    claim->participants_mask = 1ULL << (agent_id - 1);
    safe_strcpy(claim->base, base, sizeof(claim->base));
    safe_strcpy(claim->scope, scope, sizeof(claim->scope));
    claim->state = COLLAB_CLAIM_ACTIVE;
    claim->outcome = COLLAB_OUTCOME_NONE;
    claim->claimed_tick = tick;
    claim->updated_tick = tick;
    collab->claim_count++;
    agent->active_claim_id = claim->id;
    active = active_claim_count(collab);
    if (active > collab->max_parallel) collab->max_parallel = active;
    ledger_append(collab, COLLAB_EVENT_CLAIM, claim->id, agent_id, 0);
    return claim->id;
}

static CollabClaim* owned_active(Collaboration* c, int claim_id,
                                 int agent_id, long tick) {
    CollabClaim* claim = find_claim(c, claim_id);
    if (!claim || claim->state != COLLAB_CLAIM_ACTIVE) return NULL;
    if (claim->owner_id != agent_id) return NULL;
    if (tick < claim->updated_tick) return NULL;
    return claim;
}

int collaboration_heartbeat(Collaboration* collab, int claim_id,
                            int agent_id, long tick) {
    CollabClaim* claim = owned_active(collab, claim_id, agent_id, tick);
    if (!claim) return -1;
    claim->updated_tick = tick;
    return 0;
}

int collaboration_report_blocker(Collaboration* collab, int claim_id,
                                 int agent_id, const char* blocker,
                                 long tick) {
    CollabClaim* claim;
    if (!valid_text(blocker, COLLAB_TEXT_MAX)) return -1;
    if (!ledger_room(collab)) return -1;
    claim = owned_active(collab, claim_id, agent_id, tick);
    if (!claim) return -1;
    safe_strcpy(claim->last_blocker, blocker, sizeof(claim->last_blocker));
    claim->blocker_count++;
    claim->updated_tick = tick;
    ledger_append(collab, COLLAB_EVENT_BLOCKER, claim_id, agent_id, 0);
    return 0;
}

int collaboration_handoff(Collaboration* collab, int claim_id,
                          int from_agent_id, int to_agent_id, long tick) {
    CollabClaim* claim;
    CollabAgent* from;
    CollabAgent* to;
    if (!ledger_room(collab)) return -1;
    if (from_agent_id == to_agent_id) return -1;
    claim = owned_active(collab, claim_id, from_agent_id, tick);
    from = find_agent(collab, from_agent_id);
    to = find_agent(collab, to_agent_id);
    if (!claim || !from || !to) return -1;
    if (to->active_claim_id != 0) return -1;
    from->active_claim_id = 0;
    to->active_claim_id = claim_id;
    claim->owner_id = to_agent_id;
    claim->participants_mask |= 1ULL << (to_agent_id - 1);
    claim->handoff_count++;
    claim->updated_tick = tick;
    ledger_append(collab, COLLAB_EVENT_HANDOFF, claim_id, from_agent_id,
                  to_agent_id);
    return 0;
}

int collaboration_release(Collaboration* collab, int claim_id,
                          int agent_id, CollabOutcome outcome,
                          const char* outcome_ref, long tick) {
    CollabClaim* claim;
    CollabAgent* agent;
    if (outcome != COLLAB_OUTCOME_COMPLETED &&
        outcome != COLLAB_OUTCOME_BLOCKED &&
        outcome != COLLAB_OUTCOME_ABANDONED)
        return -1;
    if (!valid_text(outcome_ref, COLLAB_TEXT_MAX)) return -1;
    if (!ledger_room(collab)) return -1;
    claim = owned_active(collab, claim_id, agent_id, tick);
    agent = find_agent(collab, agent_id);
    if (!claim || !agent) return -1;
    claim->state = COLLAB_CLAIM_RELEASED;
    claim->outcome = outcome;
    safe_strcpy(claim->outcome_ref, outcome_ref, sizeof(claim->outcome_ref));
    claim->updated_tick = tick;
    agent->active_claim_id = 0;
    ledger_append(collab, COLLAB_EVENT_RELEASE, claim_id, agent_id, 0);
    return 0;
}

int collaboration_review(Collaboration* collab, int claim_id,
                         int reviewer_id, CollabVerdict verdict,
                         const char* evidence) {
    const CollabClaim* claim;
    CollabReview* review;
    int i;
    if (!collab) return -1;
    if (verdict != COLLAB_VERDICT_APPROVE &&
        verdict != COLLAB_VERDICT_OBJECT &&
        verdict != COLLAB_VERDICT_ABSTAIN)
        return -1;
    if (!valid_text(evidence, COLLAB_TEXT_MAX)) return -1;
    claim = find_claim_const(collab, claim_id);
    if (!claim || !find_agent_const(collab, reviewer_id)) return -1;
    /* Independence: nobody who ever owned the lane may review it. */
    if (claim->participants_mask & (1ULL << (reviewer_id - 1))) return -1;
    for (i = 0; i < collab->review_count; i++)
        if (collab->reviews[i].claim_id == claim_id &&
            collab->reviews[i].reviewer_id == reviewer_id)
            return -1;
    if (collab->review_count >= COLLAB_MAX_REVIEWS) return -1;
    if (!ledger_room(collab)) return -1;
    review = &collab->reviews[collab->review_count];
    memset(review, 0, sizeof(*review));
    review->id = collab->review_count + 1;
    review->claim_id = claim_id;
    review->reviewer_id = reviewer_id;
    review->verdict = verdict;
    safe_strcpy(review->evidence, evidence, sizeof(review->evidence));
    collab->review_count++;
    ledger_append(collab, COLLAB_EVENT_REVIEW, claim_id, reviewer_id, 0);
    return review->id;
}

int collaboration_resolve_objection(Collaboration* collab, int review_id,
                                    int agent_id, const char* evidence) {
    CollabReview* review;
    if (!collab || review_id < 1 || review_id > collab->review_count)
        return -1;
    if (!valid_text(evidence, COLLAB_TEXT_MAX)) return -1;
    if (!ledger_room(collab)) return -1;
    review = &collab->reviews[review_id - 1];
    if (review->verdict != COLLAB_VERDICT_OBJECT || review->resolved)
        return -1;
    if (review->reviewer_id != agent_id) return -1;
    review->resolved = 1;
    safe_strcpy(review->resolution_evidence, evidence, sizeof(review->resolution_evidence));
    ledger_append(collab, COLLAB_EVENT_OBJECTION_RESOLVED,
                  review->claim_id, agent_id, 0);
    return 0;
}

const CollabAgent* collaboration_get_agent(const Collaboration* collab,
                                           int agent_id) {
    return find_agent_const(collab, agent_id);
}

const CollabClaim* collaboration_get_claim(const Collaboration* collab,
                                           int claim_id) {
    return find_claim_const(collab, claim_id);
}

int collaboration_active_claim(const Collaboration* collab,
                               const char* lane) {
    int i;
    if (!collab || !valid_name(lane)) return 0;
    for (i = 0; i < collab->claim_count; i++)
        if (collab->claims[i].state == COLLAB_CLAIM_ACTIVE &&
            strcmp(collab->claims[i].lane, lane) == 0)
            return collab->claims[i].id;
    return 0;
}

int collaboration_consensus(const Collaboration* collab, int claim_id,
                            int required_approvals, CollabConsensus* out) {
    int i;
    if (!collab || !out || required_approvals < 1) return -1;
    if (!find_claim_const(collab, claim_id)) return -1;
    memset(out, 0, sizeof(*out));
    for (i = 0; i < collab->review_count; i++) {
        const CollabReview* r = &collab->reviews[i];
        if (r->claim_id != claim_id) continue;
        out->independent_reviewers++;
        if (r->verdict == COLLAB_VERDICT_APPROVE) out->approvals++;
        else if (r->verdict == COLLAB_VERDICT_ABSTAIN) out->abstentions++;
        else if (r->resolved) out->objections_resolved++;
        else out->objections_unresolved++;
    }
    out->reached = out->approvals >= required_approvals &&
                   out->objections_unresolved == 0;
    return 0;
}

void collaboration_stats(const Collaboration* collab, CollabStats* out) {
    int i;
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!collab) return;
    out->agents = collab->agent_count;
    out->active_claims = active_claim_count(collab);
    out->max_parallel = collab->max_parallel;
    out->total_claims = collab->claim_count;
    out->reviews = collab->review_count;
    for (i = 0; i < collab->claim_count; i++) {
        if (collab->claims[i].state == COLLAB_CLAIM_RELEASED)
            out->released_claims++;
        out->blockers += collab->claims[i].blocker_count;
        out->handoffs += collab->claims[i].handoff_count;
    }
    for (i = 0; i < collab->review_count; i++)
        if (collab->reviews[i].verdict == COLLAB_VERDICT_OBJECT &&
            !collab->reviews[i].resolved)
            out->unresolved_objections++;
}

int collaboration_ledger_count(const Collaboration* collab) {
    return collab ? collab->ledger_count : 0;
}

int collaboration_ledger_entry(const Collaboration* collab, int index,
                               CollabLedgerEntry* out) {
    if (!collab || !out || index < 0 || index >= collab->ledger_count)
        return -1;
    *out = collab->ledger[index];
    return 0;
}

static unsigned long long fnv_mix(unsigned long long h, const void* data,
                                  size_t n) {
    const unsigned char* p = (const unsigned char*)data;
    size_t i;
    for (i = 0; i < n; i++) {
        h ^= (unsigned long long)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static unsigned long long fnv_str(unsigned long long h, const char* s) {
    return fnv_mix(h, s, strlen(s) + 1);
}

static unsigned long long fnv_long(unsigned long long h, long v) {
    return fnv_mix(h, &v, sizeof(v));
}

unsigned long long collaboration_digest(const Collaboration* collab) {
    unsigned long long h = 1469598103934665603ULL;
    int i;
    if (!collab) return 0;
    for (i = 0; i < collab->agent_count; i++) {
        h = fnv_str(h, collab->agents[i].name);
        h = fnv_long(h, collab->agents[i].role_mask);
        h = fnv_long(h, collab->agents[i].active_claim_id);
    }
    for (i = 0; i < collab->claim_count; i++) {
        const CollabClaim* c = &collab->claims[i];
        h = fnv_str(h, c->lane);
        h = fnv_str(h, c->base);
        h = fnv_str(h, c->scope);
        h = fnv_long(h, c->owner_id);
        h = fnv_long(h, (long)c->state);
        h = fnv_long(h, (long)c->outcome);
        h = fnv_str(h, c->outcome_ref);
        h = fnv_long(h, c->updated_tick);
        h = fnv_long(h, c->blocker_count);
        h = fnv_long(h, c->handoff_count);
    }
    for (i = 0; i < collab->review_count; i++) {
        const CollabReview* r = &collab->reviews[i];
        h = fnv_long(h, r->claim_id);
        h = fnv_long(h, r->reviewer_id);
        h = fnv_long(h, (long)r->verdict);
        h = fnv_str(h, r->evidence);
        h = fnv_long(h, r->resolved);
    }
    h = fnv_long(h, collab->ledger_count);
    h = fnv_long(h, collab->max_parallel);
    return h;
}

const char* collaboration_event_name(CollabEvent event) {
    switch (event) {
        case COLLAB_EVENT_REGISTER: return "register";
        case COLLAB_EVENT_CLAIM: return "claim";
        case COLLAB_EVENT_BLOCKER: return "blocker";
        case COLLAB_EVENT_HANDOFF: return "handoff";
        case COLLAB_EVENT_RELEASE: return "release";
        case COLLAB_EVENT_REVIEW: return "review";
        case COLLAB_EVENT_OBJECTION_RESOLVED: return "objection_resolved";
    }
    return "unknown";
}

const char* collaboration_outcome_name(CollabOutcome outcome) {
    switch (outcome) {
        case COLLAB_OUTCOME_NONE: return "none";
        case COLLAB_OUTCOME_COMPLETED: return "completed";
        case COLLAB_OUTCOME_BLOCKED: return "blocked";
        case COLLAB_OUTCOME_ABANDONED: return "abandoned";
    }
    return "unknown";
}

const char* collaboration_verdict_name(CollabVerdict verdict) {
    switch (verdict) {
        case COLLAB_VERDICT_APPROVE: return "approve";
        case COLLAB_VERDICT_OBJECT: return "object";
        case COLLAB_VERDICT_ABSTAIN: return "abstain";
    }
    return "unknown";
}
