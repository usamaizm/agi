#ifndef COLLABORATION_H
#define COLLABORATION_H

/* Multi-agent collaboration protocol (lane BJ).
 *
 * Infrastructure beside node_bus/rsi_loop, not a registered stock
 * module and with no production caller yet. It machine-enforces the
 * coordination rules already written in docs/AGENT_ONBOARDING.md and
 * docs/AGENT_COLLABORATION.md so parallel agents cannot silently
 * collide, stall, or grade their own work:
 *
 *   register (named agent, declared roles)
 *     -> claim a lane (exclusive; one active lane per agent, so
 *        parallelism is many agents at once, never one agent
 *        smeared across scopes)
 *     -> report blockers / heartbeat (owner only, tick-monotonic)
 *     -> hand off explicitly, or release with a recorded outcome
 *     -> independent review (never by anyone who owned the lane;
 *        objections are preserved until their own reviewer resolves
 *        them with evidence)
 *
 * Every transition appends one entry to an append-only ledger;
 * entries are handed out by copy and no API mutates or removes
 * them. Consensus is a coordination signal only -- it is not a
 * truth oracle, and an unresolved objection always blocks it.
 *
 * Honest limits: identities and evidence references are
 * caller-asserted strings; this module checks protocol shape
 * (exclusivity, independence, monotonicity, completeness), not
 * whether an agent really is who it claims or evidence is sound.
 * It executes nothing, merges nothing, and promotes no knowledge.
 */

#define COLLAB_MAX_AGENTS 64
#define COLLAB_MAX_CLAIMS 128
#define COLLAB_MAX_REVIEWS 256
#define COLLAB_MAX_LEDGER 512
#define COLLAB_NAME_MAX 48
#define COLLAB_BASE_MAX 48
#define COLLAB_TEXT_MAX 96

/* Roles are task assignments, not identities or credentials. */
typedef enum {
    COLLAB_ROLE_BUILDER = 1,
    COLLAB_ROLE_MATHEMATICIAN = 2,
    COLLAB_ROLE_ARCHITECT = 4,
    COLLAB_ROLE_RED_TEAM = 8,
    COLLAB_ROLE_EVALUATOR = 16,
    COLLAB_ROLE_SYNTHESIZER = 32
} CollabRole;
#define COLLAB_ROLE_ALL 63

typedef enum {
    COLLAB_CLAIM_ACTIVE = 0,
    COLLAB_CLAIM_RELEASED
} CollabClaimState;

typedef enum {
    COLLAB_OUTCOME_NONE = 0,
    COLLAB_OUTCOME_COMPLETED,
    COLLAB_OUTCOME_BLOCKED,
    COLLAB_OUTCOME_ABANDONED
} CollabOutcome;

typedef enum {
    COLLAB_VERDICT_APPROVE = 0,
    COLLAB_VERDICT_OBJECT,
    COLLAB_VERDICT_ABSTAIN
} CollabVerdict;

typedef enum {
    COLLAB_EVENT_REGISTER = 0,
    COLLAB_EVENT_CLAIM,
    COLLAB_EVENT_BLOCKER,
    COLLAB_EVENT_HANDOFF,
    COLLAB_EVENT_RELEASE,
    COLLAB_EVENT_REVIEW,
    COLLAB_EVENT_OBJECTION_RESOLVED
} CollabEvent;

typedef struct {
    int id;
    char name[COLLAB_NAME_MAX];
    int role_mask;
    int active_claim_id; /* 0 = idle, free to claim in parallel */
} CollabAgent;

typedef struct {
    int id;
    char lane[COLLAB_NAME_MAX];
    int owner_id;
    /* Bit (agent_id-1) set for every agent who ever owned this
     * claim; none of them may review it (independence). */
    unsigned long long participants_mask;
    char base[COLLAB_BASE_MAX];   /* base commit the lane started from */
    char scope[COLLAB_TEXT_MAX];  /* one-sentence scope, fixed at claim */
    CollabClaimState state;
    CollabOutcome outcome;
    char outcome_ref[COLLAB_TEXT_MAX]; /* PR / staged path / blocker */
    long claimed_tick;
    long updated_tick;
    int blocker_count;
    int handoff_count;
    char last_blocker[COLLAB_TEXT_MAX];
} CollabClaim;

typedef struct {
    int id;
    int claim_id;
    int reviewer_id;
    CollabVerdict verdict;
    char evidence[COLLAB_TEXT_MAX];
    int resolved; /* objections only; set by their own reviewer */
    char resolution_evidence[COLLAB_TEXT_MAX];
} CollabReview;

typedef struct {
    long seq; /* monotonic from 1, append-only */
    CollabEvent event;
    int claim_id;       /* 0 for register */
    int agent_id;       /* actor */
    int other_agent_id; /* handoff target, else 0 */
} CollabLedgerEntry;

typedef struct {
    int agents;
    int active_claims;
    int max_parallel; /* high-water mark of simultaneous claims */
    int total_claims;
    int released_claims;
    int blockers;
    int handoffs;
    int reviews;
    int unresolved_objections;
} CollabStats;

typedef struct {
    int approvals;
    int abstentions;
    int objections_resolved;
    int objections_unresolved;
    int independent_reviewers;
    int reached; /* approvals >= required and no unresolved objection */
} CollabConsensus;

typedef struct {
    CollabAgent agents[COLLAB_MAX_AGENTS];
    int agent_count;
    CollabClaim claims[COLLAB_MAX_CLAIMS];
    int claim_count;
    CollabReview reviews[COLLAB_MAX_REVIEWS];
    int review_count;
    CollabLedgerEntry ledger[COLLAB_MAX_LEDGER];
    int ledger_count;
    int max_parallel;
} Collaboration;

void collaboration_init(Collaboration* collab);

/* Register a named agent with a non-empty declared role mask.
 * Duplicate names reject. Returns agent id, or -1 untouched. */
int collaboration_register(Collaboration* collab, const char* name,
                           int role_mask);

/* Claim a lane exclusively. The lane must have no active claim and
 * the agent must be idle (one lane, one scope); other agents may
 * claim other lanes at the same time -- that is the parallelism.
 * Base and scope are recorded and immutable. Returns claim id. */
int collaboration_claim(Collaboration* collab, int agent_id,
                        const char* lane, const char* base,
                        const char* scope, long tick);

/* Owner-only liveness/blocker signals on an active claim. Ticks
 * must not regress for the claim. A blocker is recorded, never
 * silent; heartbeat updates liveness without ledger spam. */
int collaboration_heartbeat(Collaboration* collab, int claim_id,
                            int agent_id, long tick);
int collaboration_report_blocker(Collaboration* collab, int claim_id,
                                 int agent_id, const char* blocker,
                                 long tick);

/* Explicit handoff: owner -> an idle registered agent. The claim,
 * its base/scope, and its history carry over; the previous owner
 * joins the participant set and can never review this claim. */
int collaboration_handoff(Collaboration* collab, int claim_id,
                          int from_agent_id, int to_agent_id, long tick);

/* Release with a recorded outcome and reference (PR number,
 * staged path, or blocker). Frees both lane and agent; the lane
 * may then be claimed again as a new claim. */
int collaboration_release(Collaboration* collab, int claim_id,
                          int agent_id, CollabOutcome outcome,
                          const char* outcome_ref, long tick);

/* Independent review with evidence. Reviewer must never have owned
 * the claim and may review it at most once. Objections are
 * preserved (minority reports) until resolved below. */
int collaboration_review(Collaboration* collab, int claim_id,
                         int reviewer_id, CollabVerdict verdict,
                         const char* evidence);

/* Only the objecting reviewer may resolve their own objection,
 * and only with evidence. Nobody can erase someone else's dissent. */
int collaboration_resolve_objection(Collaboration* collab, int review_id,
                                    int agent_id, const char* evidence);

const CollabAgent* collaboration_get_agent(const Collaboration* collab,
                                           int agent_id);
const CollabClaim* collaboration_get_claim(const Collaboration* collab,
                                           int claim_id);
/* Active claim id for a lane name, or 0 if unclaimed/unknown. */
int collaboration_active_claim(const Collaboration* collab, const char* lane);

/* Consensus for a claim against a pre-declared approval floor.
 * Returns 0 and fills *out, or -1 invalid. Reached requires the
 * floor met and zero unresolved objections. */
int collaboration_consensus(const Collaboration* collab, int claim_id,
                            int required_approvals, CollabConsensus* out);

void collaboration_stats(const Collaboration* collab, CollabStats* out);
int collaboration_ledger_count(const Collaboration* collab);
int collaboration_ledger_entry(const Collaboration* collab, int index,
                               CollabLedgerEntry* out);
/* Deterministic FNV-1a digest over protocol state (not ledger
 * order alone): equal states digest equal, any recorded change
 * moves it. Integrity check, not authentication. */
unsigned long long collaboration_digest(const Collaboration* collab);

const char* collaboration_event_name(CollabEvent event);
const char* collaboration_outcome_name(CollabOutcome outcome);
const char* collaboration_verdict_name(CollabVerdict verdict);

#endif
