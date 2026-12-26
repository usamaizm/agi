#ifndef RSI_LOOP_H
#define RSI_LOOP_H

/* Recursive self-improvement proposal-loop substrate (RSI-1).
 *
 * Infrastructure beside node_bus, not a registered stock module.
 * Production caller: production_callers (`rsi` commands). It records the verified loop a
 * candidate change must pass through:
 *
 *   propose (bar pre-registered, immutable)
 *     -> sandbox verification record (build/test/sanitizer, digest-bound)
 *     -> held-out evaluation record (judged only against the bar)
 *     -> promote, or reject
 *     -> rollback of a promoted candidate, recorded
 *
 * Every transition appends one entry to an append-only consequence
 * ledger; entries are handed out by copy and no API mutates or
 * removes them. Proposals may parent other proposals (a proposal
 * about the proposal machinery goes through the same loop, no
 * exemptions) up to a hard depth bound.
 *
 * Honest limits: this substrate executes nothing. It does not build
 * candidates, run sandboxes, evaluate held-out sets, promote code,
 * or roll anything back in the running system; callers supply those
 * results and this module judges and records them fail-closed.
 * Knowledge promotion (PROPOSED -> ACCEPTED) is not decided here.
 */

#define RSI_LOOP_MAX_PROPOSALS 64
#define RSI_LOOP_MAX_LEDGER 512
#define RSI_LOOP_MAX_DEPTH 8
#define RSI_LOOP_TARGET_MAX 48
#define RSI_LOOP_DIGEST_MAX 80

typedef enum {
    RSI_STAGE_PROPOSED = 0,
    RSI_STAGE_SANDBOX_VERIFIED,
    RSI_STAGE_EVALUATED_PASS,
    RSI_STAGE_EVALUATED_FAIL,
    RSI_STAGE_PROMOTED,
    RSI_STAGE_REJECTED,
    RSI_STAGE_ROLLED_BACK
} RsiStage;

/* Pre-registered promotion bar. Fixed at proposal time; there is
 * deliberately no API to change it afterwards, so a candidate can
 * never move its own goalposts. */
typedef struct {
    double min_gain;            /* candidate - baseline must reach this */
    int max_regressions;        /* regression count must not exceed this */
    int min_heldout_samples;    /* held-out sample floor */
    int require_sandbox_pass;   /* 1: build+test+sanitizer all required */
} RsiBar;

typedef struct {
    int build_pass;
    int test_pass;
    int sanitizer_pass;
    char candidate_digest[RSI_LOOP_DIGEST_MAX]; /* must match proposal */
} RsiSandboxRecord;

typedef struct {
    double baseline_score;
    double candidate_score;
    int heldout_samples;
    int regressions;
    int abstentions; /* counted, reported; not silently dropped */
} RsiEvaluationRecord;

typedef struct {
    int id;
    int parent_id; /* 0 = root */
    unsigned int depth;
    char target[RSI_LOOP_TARGET_MAX];
    char candidate_digest[RSI_LOOP_DIGEST_MAX];
    RsiBar bar;
    RsiStage stage;
    int sandbox_recorded;
    RsiSandboxRecord sandbox;
    int evaluation_recorded;
    RsiEvaluationRecord evaluation;
} RsiProposal;

typedef struct {
    long seq; /* monotonic from 1, append-only */
    int proposal_id;
    RsiStage from_stage;
    RsiStage to_stage;
} RsiLedgerEntry;

typedef struct {
    RsiProposal proposals[RSI_LOOP_MAX_PROPOSALS];
    int proposal_count;
    int next_id;
    RsiLedgerEntry ledger[RSI_LOOP_MAX_LEDGER];
    int ledger_count;
} RsiLoop;

void rsi_loop_init(RsiLoop* loop);

/* Propose a candidate with its bar pre-registered. parent_id 0 for
 * a root proposal; otherwise the parent must exist, be non-terminal
 * (not rejected/rolled back), and be above the depth bound.
 * Returns the proposal id, or -1 fail-closed with state untouched. */
int rsi_loop_propose(RsiLoop* loop, int parent_id, const char* target,
                     const char* candidate_digest, const RsiBar* bar);

/* Record sandbox verification. Digest must match the proposal
 * exactly; a mismatched or malformed record rejects untouched.
 * Recording a failing sandbox is allowed evidence, but such a
 * proposal can never be evaluated-pass or promoted when the bar
 * requires sandbox pass; it must be rejected instead. */
int rsi_loop_record_sandbox(RsiLoop* loop, int id,
                            const RsiSandboxRecord* record);

/* Record held-out evaluation and judge it against the immutable
 * bar. Returns 1 pass, 0 fail (stage EVALUATED_FAIL), -1 invalid.
 * Evaluation before a sandbox record rejects when the bar requires
 * sandbox pass. */
int rsi_loop_record_evaluation(RsiLoop* loop, int id,
                               const RsiEvaluationRecord* record);

/* Promote only an EVALUATED_PASS proposal. This records the
 * decision; it does not integrate code. */
int rsi_loop_promote(RsiLoop* loop, int id);

/* Reject any non-terminal proposal (evidence retained). */
int rsi_loop_reject(RsiLoop* loop, int id);

/* Roll back only a PROMOTED proposal, recorded in the ledger.
 * This records the decision; it does not revert code. */
int rsi_loop_rollback(RsiLoop* loop, int id);

const RsiProposal* rsi_loop_get(const RsiLoop* loop, int id);
int rsi_loop_ledger_count(const RsiLoop* loop);
/* Copy out ledger entry index (0-based). -1 if out of range. */
int rsi_loop_ledger_entry(const RsiLoop* loop, int index,
                          RsiLedgerEntry* out);
const char* rsi_stage_name(RsiStage stage);

#endif
