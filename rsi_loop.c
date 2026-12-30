#include "rsi_loop.h"
#include "memory_safety.h"

#include <math.h>
#include <string.h>

static int valid_text(const char* value, size_t size) {
    return value && value[0] != '\0' && strlen(value) < size;
}

static int valid_bar(const RsiBar* bar) {
    return bar && isfinite(bar->min_gain) && bar->min_gain >= 0.0 &&
           bar->max_regressions >= 0 && bar->min_heldout_samples > 0 &&
           (bar->require_sandbox_pass == 0 ||
            bar->require_sandbox_pass == 1);
}

static int valid_loop(const RsiLoop* loop) {
    return loop && loop->proposal_count >= 0 &&
           loop->proposal_count <= RSI_LOOP_MAX_PROPOSALS &&
           loop->next_id > 0 && loop->ledger_count >= 0 &&
           loop->ledger_count <= RSI_LOOP_MAX_LEDGER;
}

static RsiProposal* find_proposal(RsiLoop* loop, int id) {
    if (!valid_loop(loop) || id <= 0) return NULL;
    for (int i = 0; i < loop->proposal_count; i++) {
        if (loop->proposals[i].id == id) return &loop->proposals[i];
    }
    return NULL;
}

static int is_terminal(RsiStage stage) {
    return stage == RSI_STAGE_REJECTED || stage == RSI_STAGE_ROLLED_BACK;
}

/* Append one ledger entry and move the stage. Fails closed when the
 * ledger is full: a transition that cannot be recorded does not
 * happen. */
static int transition(RsiLoop* loop, RsiProposal* p, RsiStage to) {
    if (loop->ledger_count >= RSI_LOOP_MAX_LEDGER) return -1;
    RsiLedgerEntry* e = &loop->ledger[loop->ledger_count];
    e->seq = (long)loop->ledger_count + 1;
    e->proposal_id = p->id;
    e->from_stage = p->stage;
    e->to_stage = to;
    loop->ledger_count++;
    p->stage = to;
    return 0;
}

void rsi_loop_init(RsiLoop* loop) {
    if (!loop) return;
    memset(loop, 0, sizeof(*loop));
    loop->next_id = 1;
}

int rsi_loop_propose(RsiLoop* loop, int parent_id, const char* target,
                     const char* candidate_digest, const RsiBar* bar) {
    if (!valid_loop(loop) || parent_id < 0 ||
        !valid_text(target, RSI_LOOP_TARGET_MAX) ||
        !valid_text(candidate_digest, RSI_LOOP_DIGEST_MAX) ||
        !valid_bar(bar) ||
        loop->proposal_count >= RSI_LOOP_MAX_PROPOSALS ||
        loop->ledger_count >= RSI_LOOP_MAX_LEDGER) {
        return -1;
    }
    unsigned int depth = 0;
    if (parent_id != 0) {
        RsiProposal* parent = find_proposal(loop, parent_id);
        if (!parent || is_terminal(parent->stage) ||
            parent->depth >= RSI_LOOP_MAX_DEPTH) {
            return -1;
        }
        depth = parent->depth + 1;
    }
    RsiProposal* p = &loop->proposals[loop->proposal_count];
    memset(p, 0, sizeof(*p));
    p->id = loop->next_id;
    p->parent_id = parent_id;
    p->depth = depth;
    safe_strcpy(p->target, target, sizeof(p->target));
    safe_strcpy(p->candidate_digest, candidate_digest,
                sizeof(p->candidate_digest));
    p->bar = *bar;
    p->stage = RSI_STAGE_PROPOSED;
    /* Record creation in the ledger (PROPOSED -> PROPOSED) so the
     * append-only record covers the proposal's whole life. */
    if (transition(loop, p, RSI_STAGE_PROPOSED) != 0) {
        memset(p, 0, sizeof(*p));
        return -1;
    }
    loop->proposal_count++;
    loop->next_id++;
    return p->id;
}

static int sandbox_passed(const RsiSandboxRecord* s) {
    return s->build_pass == 1 && s->test_pass == 1 &&
           s->sanitizer_pass == 1;
}

int rsi_loop_record_sandbox(RsiLoop* loop, int id,
                            const RsiSandboxRecord* record) {
    RsiProposal* p = find_proposal(loop, id);
    if (!p || !record || p->stage != RSI_STAGE_PROPOSED ||
        p->sandbox_recorded ||
        (record->build_pass != 0 && record->build_pass != 1) ||
        (record->test_pass != 0 && record->test_pass != 1) ||
        (record->sanitizer_pass != 0 && record->sanitizer_pass != 1) ||
        !valid_text(record->candidate_digest, RSI_LOOP_DIGEST_MAX) ||
        strcmp(record->candidate_digest, p->candidate_digest) != 0) {
        return -1;
    }
    p->sandbox = *record;
    p->sandbox_recorded = 1;
    if (sandbox_passed(record)) {
        if (transition(loop, p, RSI_STAGE_SANDBOX_VERIFIED) != 0) {
            p->sandbox_recorded = 0;
            memset(&p->sandbox, 0, sizeof(p->sandbox));
            return -1;
        }
    }
    /* A failing sandbox stays PROPOSED with the evidence recorded;
     * evaluation/promotion gates below refuse it when required. */
    return 0;
}

int rsi_loop_record_evaluation(RsiLoop* loop, int id,
                               const RsiEvaluationRecord* record) {
    RsiProposal* p = find_proposal(loop, id);
    if (!p || !record || p->evaluation_recorded ||
        (p->stage != RSI_STAGE_PROPOSED &&
         p->stage != RSI_STAGE_SANDBOX_VERIFIED) ||
        !isfinite(record->baseline_score) ||
        !isfinite(record->candidate_score) ||
        record->heldout_samples < 0 || record->regressions < 0 ||
        record->abstentions < 0) {
        return -1;
    }
    if (p->bar.require_sandbox_pass &&
        !(p->sandbox_recorded && sandbox_passed(&p->sandbox))) {
        return -1;
    }
    p->evaluation = *record;
    p->evaluation_recorded = 1;
    int pass = record->candidate_score - record->baseline_score >=
                   p->bar.min_gain &&
               record->regressions <= p->bar.max_regressions &&
               record->heldout_samples >= p->bar.min_heldout_samples;
    RsiStage to = pass ? RSI_STAGE_EVALUATED_PASS : RSI_STAGE_EVALUATED_FAIL;
    if (transition(loop, p, to) != 0) {
        p->evaluation_recorded = 0;
        memset(&p->evaluation, 0, sizeof(p->evaluation));
        return -1;
    }
    return pass ? 1 : 0;
}

int rsi_loop_promote(RsiLoop* loop, int id) {
    RsiProposal* p = find_proposal(loop, id);
    if (!p || p->stage != RSI_STAGE_EVALUATED_PASS) return -1;
    return transition(loop, p, RSI_STAGE_PROMOTED);
}

int rsi_loop_reject(RsiLoop* loop, int id) {
    RsiProposal* p = find_proposal(loop, id);
    if (!p || is_terminal(p->stage) || p->stage == RSI_STAGE_PROMOTED) {
        return -1;
    }
    return transition(loop, p, RSI_STAGE_REJECTED);
}

int rsi_loop_rollback(RsiLoop* loop, int id) {
    RsiProposal* p = find_proposal(loop, id);
    if (!p || p->stage != RSI_STAGE_PROMOTED) return -1;
    return transition(loop, p, RSI_STAGE_ROLLED_BACK);
}

const RsiProposal* rsi_loop_get(const RsiLoop* loop, int id) {
    if (!valid_loop(loop) || id <= 0) return NULL;
    for (int i = 0; i < loop->proposal_count; i++) {
        if (loop->proposals[i].id == id) return &loop->proposals[i];
    }
    return NULL;
}

int rsi_loop_ledger_count(const RsiLoop* loop) {
    return valid_loop(loop) ? loop->ledger_count : -1;
}

int rsi_loop_ledger_entry(const RsiLoop* loop, int index,
                          RsiLedgerEntry* out) {
    if (!valid_loop(loop) || !out || index < 0 ||
        index >= loop->ledger_count) {
        return -1;
    }
    *out = loop->ledger[index];
    return 0;
}

const char* rsi_stage_name(RsiStage stage) {
    switch (stage) {
        case RSI_STAGE_PROPOSED: return "proposed";
        case RSI_STAGE_SANDBOX_VERIFIED: return "sandbox_verified";
        case RSI_STAGE_EVALUATED_PASS: return "evaluated_pass";
        case RSI_STAGE_EVALUATED_FAIL: return "evaluated_fail";
        case RSI_STAGE_PROMOTED: return "promoted";
        case RSI_STAGE_REJECTED: return "rejected";
        case RSI_STAGE_ROLLED_BACK: return "rolled_back";
    }
    return "unknown";
}
