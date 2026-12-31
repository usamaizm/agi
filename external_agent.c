#include "external_agent.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>

/* A recorded string must be non-empty, fit its field, and carry
 * no control characters: the ledger is a record other agents
 * read, so it never stores terminal escapes or torn text. */
static int valid_text(const char* s, unsigned long max_len) {
    unsigned long n = 0;
    if (!s || !s[0]) return 0;
    while (s[n]) {
        unsigned char c = (unsigned char)s[n];
        if (c < 0x20 || c == 0x7f) return 0;
        n++;
        if (n >= max_len) return 0;
    }
    return 1;
}

static ExternalAgent* find_agent(ExternalAgentSurface* surface, int id) {
    int i;
    if (!surface || id < 1) return NULL;
    for (i = 0; i < surface->agent_count; i++)
        if (surface->agents[i].id == id) return &surface->agents[i];
    return NULL;
}

static ExternalProposal* find_proposal(ExternalAgentSurface* surface,
                                       int id) {
    int i;
    if (!surface || id < 1) return NULL;
    for (i = 0; i < surface->proposal_count; i++)
        if (surface->proposals[i].id == id) return &surface->proposals[i];
    return NULL;
}

static ExternalClaim* active_claim_for_lane(ExternalAgentSurface* surface,
                                            const char* lane) {
    int i;
    for (i = 0; i < surface->claim_count; i++)
        if (surface->claims[i].outcome == EXTERNAL_CLAIM_ACTIVE &&
            strcmp(surface->claims[i].lane, lane) == 0)
            return &surface->claims[i];
    return NULL;
}

/* Every mutation needs a ledger slot reserved up front, so a
 * full ledger rejects the operation instead of recording it
 * partially. Returns 0 when no slot is available. */
static int ledger_room(const ExternalAgentSurface* surface) {
    return surface->ledger_count < EXTERNAL_AGENT_MAX_LEDGER;
}

static void ledger_append(ExternalAgentSurface* surface,
                          ExternalLedgerKind kind, int agent_id,
                          int ref_id, int proposal_id) {
    ExternalLedgerEntry* e = &surface->ledger[surface->ledger_count];
    e->seq = (long)surface->ledger_count + 1;
    e->kind = kind;
    e->agent_id = agent_id;
    e->ref_id = ref_id;
    e->proposal_id = proposal_id;
    surface->ledger_count++;
}

void external_agent_init(ExternalAgentSurface* surface) {
    if (surface) memset(surface, 0, sizeof(*surface));
}

int external_agent_register(ExternalAgentSurface* surface,
                            const char* name,
                            unsigned int capabilities) {
    ExternalAgent* agent;
    int i;
    if (!surface || !valid_text(name, EXTERNAL_AGENT_NAME_MAX))
        return -1;
    if (capabilities == 0 || (capabilities & ~EXTERNAL_AGENT_CAP_ALL))
        return -1;
    if (surface->agent_count >= EXTERNAL_AGENT_MAX_AGENTS ||
        !ledger_room(surface))
        return -1;
    for (i = 0; i < surface->agent_count; i++)
        if (strcmp(surface->agents[i].name, name) == 0) return -1;
    agent = &surface->agents[surface->agent_count];
    memset(agent, 0, sizeof(*agent));
    agent->id = surface->agent_count + 1;
    safe_strcpy(agent->name, name, sizeof(agent->name));
    agent->capabilities = capabilities;
    surface->agent_count++;
    ledger_append(surface, EXTERNAL_LEDGER_REGISTERED, agent->id,
                  agent->id, 0);
    return agent->id;
}

int external_agent_is_authoritative(const ExternalAgentSurface* surface,
                                    int agent_id) {
    (void)surface;
    (void)agent_id;
    return 0;
}

int external_agent_has_capability(const ExternalAgentSurface* surface,
                                  int agent_id, unsigned int capability) {
    int i;
    if (!surface || capability == 0 ||
        (capability & ~EXTERNAL_AGENT_CAP_ALL))
        return 0;
    for (i = 0; i < surface->agent_count; i++)
        if (surface->agents[i].id == agent_id)
            return (surface->agents[i].capabilities & capability) ==
                   capability;
    return 0;
}

int external_agent_claim_lane(ExternalAgentSurface* surface, int agent_id,
                              const char* lane, const char* base,
                              const char* scope) {
    ExternalAgent* agent = find_agent(surface, agent_id);
    ExternalClaim* claim;
    int i;
    if (!agent || !valid_text(lane, EXTERNAL_AGENT_LANE_MAX) ||
        !valid_text(base, EXTERNAL_AGENT_BASE_MAX) ||
        !valid_text(scope, EXTERNAL_AGENT_SCOPE_MAX))
        return -1;
    if (surface->claim_count >= EXTERNAL_AGENT_MAX_CLAIMS ||
        !ledger_room(surface))
        return -1;
    if (active_claim_for_lane(surface, lane)) return -1;
    for (i = 0; i < surface->claim_count; i++)
        if (surface->claims[i].outcome == EXTERNAL_CLAIM_ACTIVE &&
            surface->claims[i].agent_id == agent_id)
            return -1; /* one active lane per agent */
    claim = &surface->claims[surface->claim_count];
    memset(claim, 0, sizeof(*claim));
    claim->id = surface->claim_count + 1;
    claim->agent_id = agent_id;
    safe_strcpy(claim->lane, lane, sizeof(claim->lane));
    safe_strcpy(claim->base, base, sizeof(claim->base));
    safe_strcpy(claim->scope, scope, sizeof(claim->scope));
    claim->outcome = EXTERNAL_CLAIM_ACTIVE;
    surface->claim_count++;
    agent->claims_made++;
    ledger_append(surface, EXTERNAL_LEDGER_CLAIMED, agent_id, claim->id, 0);
    return claim->id;
}

int external_agent_release_lane(ExternalAgentSurface* surface, int agent_id,
                                const char* lane,
                                ExternalClaimOutcome outcome) {
    ExternalClaim* claim;
    if (!surface || !find_agent(surface, agent_id) ||
        !valid_text(lane, EXTERNAL_AGENT_LANE_MAX))
        return -1;
    if (outcome != EXTERNAL_CLAIM_COMPLETED &&
        outcome != EXTERNAL_CLAIM_BLOCKED &&
        outcome != EXTERNAL_CLAIM_HANDOFF)
        return -1;
    if (!ledger_room(surface)) return -1;
    claim = active_claim_for_lane(surface, lane);
    if (!claim || claim->agent_id != agent_id) return -1;
    claim->outcome = outcome;
    ledger_append(surface, EXTERNAL_LEDGER_RELEASED, agent_id,
                  claim->id, 0);
    return 0;
}

int external_agent_submit_proposal(ExternalAgentSurface* surface,
                                   int agent_id, const char* lane,
                                   const char* target,
                                   const char* candidate_digest,
                                   double min_gain, int max_regressions,
                                   int min_heldout_samples) {
    ExternalAgent* agent = find_agent(surface, agent_id);
    ExternalClaim* claim;
    ExternalProposal* proposal;
    int i;
    if (!agent || !valid_text(lane, EXTERNAL_AGENT_LANE_MAX) ||
        !valid_text(target, EXTERNAL_AGENT_TARGET_MAX) ||
        !valid_text(candidate_digest, EXTERNAL_AGENT_DIGEST_MAX))
        return -1;
    if (!isfinite(min_gain) || max_regressions < 0 ||
        min_heldout_samples < 1)
        return -1;
    if (!external_agent_has_capability(surface, agent_id,
                                       EXTERNAL_AGENT_CAP_PROPOSE))
        return -1;
    if (surface->proposal_count >= EXTERNAL_AGENT_MAX_PROPOSALS ||
        !ledger_room(surface))
        return -1;
    claim = active_claim_for_lane(surface, lane);
    if (!claim || claim->agent_id != agent_id) return -1;
    for (i = 0; i < surface->proposal_count; i++)
        if (strcmp(surface->proposals[i].candidate_digest,
                   candidate_digest) == 0)
            return -1; /* same digest, same candidate: no re-roll */
    proposal = &surface->proposals[surface->proposal_count];
    memset(proposal, 0, sizeof(*proposal));
    proposal->id = surface->proposal_count + 1;
    proposal->agent_id = agent_id;
    proposal->claim_id = claim->id;
    safe_strcpy(proposal->lane, lane, sizeof(proposal->lane));
    safe_strcpy(proposal->target, target, sizeof(proposal->target));
    safe_strcpy(proposal->candidate_digest, candidate_digest, sizeof(proposal->candidate_digest));
    proposal->min_gain = min_gain;
    proposal->max_regressions = max_regressions;
    proposal->min_heldout_samples = min_heldout_samples;
    proposal->status = EXTERNAL_PROPOSAL_SUBMITTED;
    surface->proposal_count++;
    agent->proposals_submitted++;
    ledger_append(surface, EXTERNAL_LEDGER_PROPOSED, agent_id,
                  proposal->id, proposal->id);
    return proposal->id;
}

int external_agent_review(ExternalAgentSurface* surface, int reviewer_id,
                          int proposal_id, ExternalReviewVerdict verdict,
                          const char* basis) {
    ExternalAgent* reviewer = find_agent(surface, reviewer_id);
    ExternalProposal* proposal = find_proposal(surface, proposal_id);
    ExternalReview* review;
    int i;
    if (!reviewer || !proposal ||
        !valid_text(basis, EXTERNAL_AGENT_BASIS_MAX))
        return -1;
    if (verdict != EXTERNAL_REVIEW_PASS && verdict != EXTERNAL_REVIEW_FAIL &&
        verdict != EXTERNAL_REVIEW_ABSTAIN)
        return -1;
    if (!external_agent_has_capability(surface, reviewer_id,
                                       EXTERNAL_AGENT_CAP_REVIEW))
        return -1;
    if (proposal->agent_id == reviewer_id) return -1; /* no self-review */
    if (proposal->status != EXTERNAL_PROPOSAL_SUBMITTED) return -1;
    if (surface->review_count >= EXTERNAL_AGENT_MAX_REVIEWS ||
        !ledger_room(surface))
        return -1;
    for (i = 0; i < surface->review_count; i++)
        if (surface->reviews[i].proposal_id == proposal_id &&
            surface->reviews[i].reviewer_id == reviewer_id)
            return -1; /* one recorded opinion per reviewer */
    review = &surface->reviews[surface->review_count];
    memset(review, 0, sizeof(*review));
    review->id = surface->review_count + 1;
    review->proposal_id = proposal_id;
    review->reviewer_id = reviewer_id;
    review->verdict = verdict;
    safe_strcpy(review->basis, basis, sizeof(review->basis));
    surface->review_count++;
    proposal->review_count++;
    if (verdict == EXTERNAL_REVIEW_PASS) proposal->reviews_pass++;
    else if (verdict == EXTERNAL_REVIEW_FAIL) proposal->reviews_fail++;
    else proposal->reviews_abstain++;
    reviewer->reviews_given++;
    reviewer->credit += 1; /* recorded evidence, not authority */
    ledger_append(surface, EXTERNAL_LEDGER_REVIEWED, reviewer_id,
                  review->id, proposal_id);
    return review->id;
}

int external_agent_record_verdict(ExternalAgentSurface* surface,
                                  int proposal_id,
                                  ExternalProposalStatus verdict) {
    ExternalProposal* proposal = find_proposal(surface, proposal_id);
    ExternalAgent* author;
    if (!proposal) return -1;
    if (verdict != EXTERNAL_PROPOSAL_PASSED &&
        verdict != EXTERNAL_PROPOSAL_FAILED &&
        verdict != EXTERNAL_PROPOSAL_ABSTAINED)
        return -1;
    if (proposal->status != EXTERNAL_PROPOSAL_SUBMITTED) return -1;
    if (!ledger_room(surface)) return -1;
    author = find_agent(surface, proposal->agent_id);
    if (!author) return -1;
    proposal->status = verdict;
    if (verdict == EXTERNAL_PROPOSAL_PASSED) {
        author->proposals_passed++;
        author->credit += 10;
    } else if (verdict == EXTERNAL_PROPOSAL_FAILED) {
        author->proposals_failed++;
    } else {
        author->proposals_abstained++;
    }
    ledger_append(surface, EXTERNAL_LEDGER_VERDICT, 0, proposal_id,
                  proposal_id);
    return 0;
}

const ExternalAgent* external_agent_get(const ExternalAgentSurface* surface,
                                        int agent_id) {
    int i;
    if (!surface) return NULL;
    for (i = 0; i < surface->agent_count; i++)
        if (surface->agents[i].id == agent_id) return &surface->agents[i];
    return NULL;
}

const ExternalProposal* external_agent_get_proposal(
    const ExternalAgentSurface* surface, int proposal_id) {
    int i;
    if (!surface) return NULL;
    for (i = 0; i < surface->proposal_count; i++)
        if (surface->proposals[i].id == proposal_id)
            return &surface->proposals[i];
    return NULL;
}

const ExternalClaim* external_agent_lane_holder(
    const ExternalAgentSurface* surface, const char* lane) {
    int i;
    if (!surface || !valid_text(lane, EXTERNAL_AGENT_LANE_MAX)) return NULL;
    for (i = 0; i < surface->claim_count; i++)
        if (surface->claims[i].outcome == EXTERNAL_CLAIM_ACTIVE &&
            strcmp(surface->claims[i].lane, lane) == 0)
            return &surface->claims[i];
    return NULL;
}

int external_agent_ledger_count(const ExternalAgentSurface* surface) {
    return surface ? surface->ledger_count : -1;
}

int external_agent_ledger_entry(const ExternalAgentSurface* surface,
                                int index, ExternalLedgerEntry* out) {
    if (!surface || !out || index < 0 || index >= surface->ledger_count)
        return -1;
    *out = surface->ledger[index];
    return 0;
}

int external_agent_delta_since(const ExternalAgentSurface* surface,
                               long since_seq, ExternalLedgerEntry* out,
                               int max_out) {
    int total = 0;
    int i;
    if (!surface || since_seq < 0 || max_out < 0) return -1;
    if (max_out > 0 && !out) return -1;
    for (i = 0; i < surface->ledger_count; i++) {
        if (surface->ledger[i].seq > since_seq) {
            if (total < max_out) out[total] = surface->ledger[i];
            total++;
        }
    }
    return total;
}

const char* external_agent_status_name(ExternalProposalStatus status) {
    switch (status) {
        case EXTERNAL_PROPOSAL_SUBMITTED: return "submitted";
        case EXTERNAL_PROPOSAL_PASSED: return "passed";
        case EXTERNAL_PROPOSAL_FAILED: return "failed";
        case EXTERNAL_PROPOSAL_ABSTAINED: return "abstained";
    }
    return "unknown";
}

const char* external_agent_ledger_kind_name(ExternalLedgerKind kind) {
    switch (kind) {
        case EXTERNAL_LEDGER_REGISTERED: return "registered";
        case EXTERNAL_LEDGER_CLAIMED: return "claimed";
        case EXTERNAL_LEDGER_RELEASED: return "released";
        case EXTERNAL_LEDGER_PROPOSED: return "proposed";
        case EXTERNAL_LEDGER_REVIEWED: return "reviewed";
        case EXTERNAL_LEDGER_VERDICT: return "verdict";
    }
    return "unknown";
}
