#ifndef EXTERNAL_AGENT_H
#define EXTERNAL_AGENT_H

/* External-agent breakthrough surface, slice 1 (lane AX).
 *
 * Infrastructure beside node_bus/rsi_loop, not a registered stock
 * module and with no production caller yet. It is the in-process
 * record behind docs/AGENT_ONBOARDING.md: other agents may join,
 * claim a lane without colliding, submit a digest-bound proposal
 * with its bar pre-registered, review each other's proposals, and
 * read back exactly what changed since they last looked (the
 * delta is the curriculum). Credit counts recorded events only.
 *
 * Authority boundary, deliberate and total: registration, lane
 * claims, proposals, reviews, and credit confer NO authority.
 * external_agent_is_authoritative() is always 0. Nothing here
 * promotes knowledge (PROPOSED -> ACCEPTED is not decided here),
 * promotes or integrates code, merges, or executes anything.
 * A verdict is recorded by the system side after its own
 * sandbox/held-out evaluation (rsi_loop / its executor); an
 * external agent can never verdict, review, or credit itself.
 *
 * Honest limits: identity is a caller-asserted name, not
 * authentication; there is no network transport, persistence, or
 * sandbox here. Fail-closed throughout: unknown/duplicate agents,
 * colliding lane claims, proposals without an owned active claim,
 * self-review, duplicate review, and malformed strings reject
 * with state untouched. The ledger is append-only and handed out
 * by copy.
 */

#define EXTERNAL_AGENT_MAX_AGENTS 32
#define EXTERNAL_AGENT_MAX_CLAIMS 64
#define EXTERNAL_AGENT_MAX_PROPOSALS 64
#define EXTERNAL_AGENT_MAX_REVIEWS 256
#define EXTERNAL_AGENT_MAX_LEDGER 512
#define EXTERNAL_AGENT_NAME_MAX 48
#define EXTERNAL_AGENT_LANE_MAX 48
#define EXTERNAL_AGENT_SCOPE_MAX 96
#define EXTERNAL_AGENT_BASE_MAX 48
#define EXTERNAL_AGENT_TARGET_MAX 48
#define EXTERNAL_AGENT_DIGEST_MAX 80
#define EXTERNAL_AGENT_BASIS_MAX 96

/* Claimed capabilities. A claim is a statement, not a grant:
 * submission/review check the relevant bit, nothing checks more. */
#define EXTERNAL_AGENT_CAP_PROPOSE 0x01u
#define EXTERNAL_AGENT_CAP_REVIEW 0x02u
#define EXTERNAL_AGENT_CAP_RESEARCH 0x04u
#define EXTERNAL_AGENT_CAP_EVALUATE 0x08u
#define EXTERNAL_AGENT_CAP_ALL 0x0fu

typedef enum {
    EXTERNAL_CLAIM_ACTIVE = 0,
    EXTERNAL_CLAIM_COMPLETED,
    EXTERNAL_CLAIM_BLOCKED,
    EXTERNAL_CLAIM_HANDOFF
} ExternalClaimOutcome;

typedef enum {
    EXTERNAL_PROPOSAL_SUBMITTED = 0, /* awaiting system verdict */
    EXTERNAL_PROPOSAL_PASSED,        /* system verdict: pass */
    EXTERNAL_PROPOSAL_FAILED,        /* system verdict: fail */
    EXTERNAL_PROPOSAL_ABSTAINED      /* system verdict: abstain */
} ExternalProposalStatus;

typedef enum {
    EXTERNAL_REVIEW_PASS = 0,
    EXTERNAL_REVIEW_FAIL,
    EXTERNAL_REVIEW_ABSTAIN
} ExternalReviewVerdict;

typedef enum {
    EXTERNAL_LEDGER_REGISTERED = 0,
    EXTERNAL_LEDGER_CLAIMED,
    EXTERNAL_LEDGER_RELEASED,
    EXTERNAL_LEDGER_PROPOSED,
    EXTERNAL_LEDGER_REVIEWED,
    EXTERNAL_LEDGER_VERDICT
} ExternalLedgerKind;

typedef struct {
    int id;
    char name[EXTERNAL_AGENT_NAME_MAX];
    unsigned int capabilities;
    int claims_made;
    int proposals_submitted;
    int reviews_given;
    int proposals_passed;   /* system verdicts, not self-reported */
    int proposals_failed;
    int proposals_abstained;
    long credit; /* recorded events only; confers no authority */
} ExternalAgent;

typedef struct {
    int id;
    int agent_id;
    char lane[EXTERNAL_AGENT_LANE_MAX];
    char base[EXTERNAL_AGENT_BASE_MAX];
    char scope[EXTERNAL_AGENT_SCOPE_MAX];
    ExternalClaimOutcome outcome; /* ACTIVE until released */
} ExternalClaim;

typedef struct {
    int id;
    int agent_id;
    int claim_id;
    char lane[EXTERNAL_AGENT_LANE_MAX];
    char target[EXTERNAL_AGENT_TARGET_MAX];
    char candidate_digest[EXTERNAL_AGENT_DIGEST_MAX];
    /* Pre-registered bar, fixed at submission; no API moves it. */
    double min_gain;
    int max_regressions;
    int min_heldout_samples;
    ExternalProposalStatus status;
    int review_count;
    int reviews_pass;
    int reviews_fail;
    int reviews_abstain;
} ExternalProposal;

typedef struct {
    int id;
    int proposal_id;
    int reviewer_id;
    ExternalReviewVerdict verdict;
    char basis[EXTERNAL_AGENT_BASIS_MAX];
} ExternalReview;

typedef struct {
    long seq; /* monotonic from 1, append-only */
    ExternalLedgerKind kind;
    int agent_id;    /* actor; 0 for a system verdict */
    int ref_id;      /* claim/proposal/review id, by kind */
    int proposal_id; /* set for proposed/reviewed/verdict, else 0 */
} ExternalLedgerEntry;

typedef struct {
    ExternalAgent agents[EXTERNAL_AGENT_MAX_AGENTS];
    int agent_count;
    ExternalClaim claims[EXTERNAL_AGENT_MAX_CLAIMS];
    int claim_count;
    ExternalProposal proposals[EXTERNAL_AGENT_MAX_PROPOSALS];
    int proposal_count;
    ExternalReview reviews[EXTERNAL_AGENT_MAX_REVIEWS];
    int review_count;
    ExternalLedgerEntry ledger[EXTERNAL_AGENT_MAX_LEDGER];
    int ledger_count;
} ExternalAgentSurface;

void external_agent_init(ExternalAgentSurface* surface);

/* Register a caller-asserted identity. Names are unique; the
 * capability mask must be a non-empty subset of CAP_ALL.
 * Returns the agent id, or -1 fail-closed with state untouched. */
int external_agent_register(ExternalAgentSurface* surface,
                            const char* name,
                            unsigned int capabilities);

/* Registration confers no authority, ever. Always 0, including
 * for unknown ids: there is no tier to climb into promotion. */
int external_agent_is_authoritative(const ExternalAgentSurface* surface,
                                    int agent_id);
int external_agent_has_capability(const ExternalAgentSurface* surface,
                                  int agent_id, unsigned int capability);

/* Claim a lane exclusively: one active claim per lane and one
 * active claim per agent, so collisions reject instead of
 * silently sharing scope. Base and scope are recorded verbatim.
 * Returns the claim id, or -1 fail-closed. */
int external_agent_claim_lane(ExternalAgentSurface* surface, int agent_id,
                              const char* lane, const char* base,
                              const char* scope);

/* Release an owned active claim with an explicit outcome
 * (completed / blocked / handoff). The lane then frees for the
 * next agent; the claim record is retained. 0 ok, -1 reject. */
int external_agent_release_lane(ExternalAgentSurface* surface, int agent_id,
                                const char* lane,
                                ExternalClaimOutcome outcome);

/* Submit a proposal under an owned active claim. Requires the
 * PROPOSE capability; the digest must be new (a resubmitted
 * digest is a duplicate, not a second chance at the bar) and
 * the bar is fixed here, before any evaluation. Returns the
 * proposal id, or -1 fail-closed. Submission executes and
 * promotes nothing. */
int external_agent_submit_proposal(ExternalAgentSurface* surface,
                                   int agent_id, const char* lane,
                                   const char* target,
                                   const char* candidate_digest,
                                   double min_gain, int max_regressions,
                                   int min_heldout_samples);

/* Review another agent's pending proposal. Requires the REVIEW
 * capability; self-review and a second review by the same agent
 * reject. A review is evidence with a stated basis, never a
 * verdict. Returns the review id, or -1 fail-closed. */
int external_agent_review(ExternalAgentSurface* surface, int reviewer_id,
                          int proposal_id, ExternalReviewVerdict verdict,
                          const char* basis);

/* Record the system-side verdict after sandbox/held-out
 * evaluation elsewhere. Deliberately takes no agent id: no
 * external agent can verdict a proposal, its own or another's.
 * Only a SUBMITTED proposal can be verdicted, exactly once;
 * abstention is a counted outcome, not a hidden drop.
 * 0 ok, -1 reject. */
int external_agent_record_verdict(ExternalAgentSurface* surface,
                                  int proposal_id,
                                  ExternalProposalStatus verdict);

const ExternalAgent* external_agent_get(const ExternalAgentSurface* surface,
                                        int agent_id);
const ExternalProposal* external_agent_get_proposal(
    const ExternalAgentSurface* surface, int proposal_id);
/* Active claim on a lane, or NULL. */
const ExternalClaim* external_agent_lane_holder(
    const ExternalAgentSurface* surface, const char* lane);

int external_agent_ledger_count(const ExternalAgentSurface* surface);
/* Copy out ledger entry index (0-based). -1 if out of range. */
int external_agent_ledger_entry(const ExternalAgentSurface* surface,
                                int index, ExternalLedgerEntry* out);
/* Returning-agent delta: copy up to max_out entries with
 * seq > since_seq into out (out may be NULL to count only).
 * Returns the total number available, or -1 on bad input.
 * Truncation is therefore visible, never silent. */
int external_agent_delta_since(const ExternalAgentSurface* surface,
                               long since_seq, ExternalLedgerEntry* out,
                               int max_out);

const char* external_agent_status_name(ExternalProposalStatus status);
const char* external_agent_ledger_kind_name(ExternalLedgerKind kind);

#endif
