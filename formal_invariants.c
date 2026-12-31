#include "formal_invariants.h"

#include <math.h>
#include <string.h>

/* Fixed text field: non-empty and NUL-terminated within its bound.
 * memchr, not strlen: a corrupted unterminated field must be
 * detected, not read past. */
static int text_ok(const char* s, size_t max) {
    return s[0] != '\0' && memchr(s, '\0', max) != NULL;
}

static int basis_valid(KbBasis b) {
    return b >= KB_BASIS_NONE && b <= KB_BASIS_MEASUREMENT;
}

int formal_kb_transition_legal(KbFactStatus from, KbFactStatus to,
                               KbBasis basis) {
    if (!basis_valid(basis)) return 0;
    if (from == KB_FACT_PROPOSED && to == KB_FACT_ACCEPTED)
        return basis != KB_BASIS_NONE;
    if (to == KB_FACT_RETRACTED)
        return from == KB_FACT_PROPOSED || from == KB_FACT_ACCEPTED;
    return 0;
}

int formal_rsi_transition_legal(RsiStage from, RsiStage to) {
    switch (from) {
        case RSI_STAGE_PROPOSED:
            return to == RSI_STAGE_PROPOSED ||
                   to == RSI_STAGE_SANDBOX_VERIFIED ||
                   to == RSI_STAGE_EVALUATED_PASS ||
                   to == RSI_STAGE_EVALUATED_FAIL ||
                   to == RSI_STAGE_REJECTED;
        case RSI_STAGE_SANDBOX_VERIFIED:
            return to == RSI_STAGE_EVALUATED_PASS ||
                   to == RSI_STAGE_EVALUATED_FAIL ||
                   to == RSI_STAGE_REJECTED;
        case RSI_STAGE_EVALUATED_PASS:
            return to == RSI_STAGE_PROMOTED || to == RSI_STAGE_REJECTED;
        case RSI_STAGE_EVALUATED_FAIL:
            return to == RSI_STAGE_REJECTED;
        case RSI_STAGE_PROMOTED:
            return to == RSI_STAGE_ROLLED_BACK;
        case RSI_STAGE_REJECTED:
        case RSI_STAGE_ROLLED_BACK:
            return 0;
    }
    return 0;
}

FormalViolation formal_kb_check(const KnowledgeBase* kb) {
    if (!kb) return FORMAL_ERR_NULL;
    if (kb->node_count > KB_MAX_NODES || kb->edge_count > KB_MAX_EDGES ||
        kb->capability_count > KB_MAX_CAPABILITIES ||
        kb->fact_count > KB_MAX_FACTS || kb->next_fact_id == 0)
        return FORMAL_ERR_COUNT;

    for (size_t i = 0; i < kb->node_count; i++) {
        const KbNode* n = &kb->nodes[i];
        if (!text_ok(n->name, KB_NAME_MAX)) return FORMAL_ERR_TEXT;
        if (n->kind < KB_NODE_MODULE || n->kind > KB_NODE_LEGACY ||
            n->tier < KB_TIER_UNKNOWN || n->tier > KB_TIER_REMOVE ||
            n->presence < KB_PRESENCE_UNKNOWN ||
            n->presence > KB_PRESENCE_ABSENT)
            return FORMAL_ERR_STATUS;
        for (size_t j = i + 1; j < kb->node_count; j++)
            if (strcmp(n->name, kb->nodes[j].name) == 0)
                return FORMAL_ERR_DUPLICATE;
    }

    for (size_t i = 0; i < kb->edge_count; i++) {
        const KbEdge* e = &kb->edges[i];
        if (!text_ok(e->from, KB_NAME_MAX) ||
            !text_ok(e->to, KB_NAME_MAX) ||
            !text_ok(e->relation, KB_NAME_MAX))
            return FORMAL_ERR_TEXT;
        if ((e->learned != 0 && e->learned != 1) ||
            strcmp(e->from, e->to) == 0 ||
            !kb_map_find(kb, e->from) || !kb_map_find(kb, e->to))
            return FORMAL_ERR_EDGE;
        for (size_t j = i + 1; j < kb->edge_count; j++) {
            const KbEdge* o = &kb->edges[j];
            if (strcmp(e->from, o->from) == 0 &&
                strcmp(e->to, o->to) == 0 &&
                strcmp(e->relation, o->relation) == 0)
                return FORMAL_ERR_EDGE;
        }
    }

    for (size_t i = 0; i < kb->capability_count; i++) {
        const KbCapability* c = &kb->capabilities[i];
        if (!text_ok(c->name, KB_NAME_MAX) ||
            memchr(c->limit, '\0', KB_TEXT_MAX) == NULL)
            return FORMAL_ERR_TEXT;
        if (c->level < KB_CAP_UNKNOWN || c->level > KB_CAP_ABSENT)
            return FORMAL_ERR_STATUS;
        if (c->level == KB_CAP_VERIFIED && c->evidence == 0)
            return FORMAL_ERR_EVIDENCE;
        for (size_t j = i + 1; j < kb->capability_count; j++)
            if (strcmp(c->name, kb->capabilities[j].name) == 0)
                return FORMAL_ERR_DUPLICATE;
    }

    uint32_t prev_id = 0;
    for (size_t i = 0; i < kb->fact_count; i++) {
        const KbFact* f = &kb->facts[i];
        if (f->id == 0 || f->id <= prev_id ||
            f->id >= kb->next_fact_id)
            return FORMAL_ERR_ID;
        prev_id = f->id;
        if (!text_ok(f->subject, KB_NAME_MAX) ||
            !text_ok(f->predicate, KB_NAME_MAX) ||
            !text_ok(f->object, KB_NAME_MAX) ||
            !text_ok(f->source, KB_NAME_MAX))
            return FORMAL_ERR_TEXT;
        if (f->status < KB_FACT_PROPOSED || f->status > KB_FACT_RETRACTED)
            return FORMAL_ERR_STATUS;
        if (!basis_valid(f->basis)) return FORMAL_ERR_BASIS;
        /* The epistemic gate: acceptance carries its basis, and a
         * merely proposed fact carries none. A retracted fact keeps
         * whatever basis it had — retraction erases nothing. */
        if (f->status == KB_FACT_ACCEPTED && f->basis == KB_BASIS_NONE)
            return FORMAL_ERR_BASIS;
        if (f->status == KB_FACT_PROPOSED && f->basis != KB_BASIS_NONE)
            return FORMAL_ERR_BASIS;
        if (!isfinite(f->confidence) || f->confidence < 0.0 ||
            f->confidence > 1.0)
            return FORMAL_ERR_CONFIDENCE;
        if (f->valid_from < 0 || f->valid_until < 0 ||
            (f->valid_until != 0 && f->valid_from != 0 &&
             f->valid_until < f->valid_from))
            return FORMAL_ERR_INTERVAL;
        if (f->has_spatial != 0 && f->has_spatial != 1)
            return FORMAL_ERR_STATUS;
        for (size_t j = i + 1; j < kb->fact_count; j++) {
            const KbFact* o = &kb->facts[j];
            if (f->status != KB_FACT_RETRACTED &&
                o->status != KB_FACT_RETRACTED &&
                strcmp(f->subject, o->subject) == 0 &&
                strcmp(f->predicate, o->predicate) == 0 &&
                strcmp(f->object, o->object) == 0)
                return FORMAL_ERR_DUPLICATE;
        }
    }
    return FORMAL_OK;
}

static int bar_ok(const RsiBar* bar) {
    return isfinite(bar->min_gain) && bar->min_gain >= 0.0 &&
           bar->max_regressions >= 0 && bar->min_heldout_samples > 0 &&
           (bar->require_sandbox_pass == 0 ||
            bar->require_sandbox_pass == 1);
}

static int sandbox_passed(const RsiSandboxRecord* s) {
    return s->build_pass == 1 && s->test_pass == 1 &&
           s->sanitizer_pass == 1;
}

static int evaluation_passes(const RsiProposal* p) {
    const RsiEvaluationRecord* e = &p->evaluation;
    return e->candidate_score - e->baseline_score >= p->bar.min_gain &&
           e->regressions <= p->bar.max_regressions &&
           e->heldout_samples >= p->bar.min_heldout_samples;
}

FormalViolation formal_rsi_check(const RsiLoop* loop) {
    if (!loop) return FORMAL_ERR_NULL;
    if (loop->proposal_count < 0 ||
        loop->proposal_count > RSI_LOOP_MAX_PROPOSALS ||
        loop->ledger_count < 0 ||
        loop->ledger_count > RSI_LOOP_MAX_LEDGER || loop->next_id <= 0)
        return FORMAL_ERR_COUNT;

    int prev_id = 0;
    for (int i = 0; i < loop->proposal_count; i++) {
        const RsiProposal* p = &loop->proposals[i];
        if (p->id <= prev_id || p->id >= loop->next_id)
            return FORMAL_ERR_ID;
        prev_id = p->id;
        if (!text_ok(p->target, RSI_LOOP_TARGET_MAX) ||
            !text_ok(p->candidate_digest, RSI_LOOP_DIGEST_MAX))
            return FORMAL_ERR_TEXT;
        if (p->stage < RSI_STAGE_PROPOSED ||
            p->stage > RSI_STAGE_ROLLED_BACK)
            return FORMAL_ERR_STATUS;
        if (!bar_ok(&p->bar)) return FORMAL_ERR_BAR;
        if (p->depth > RSI_LOOP_MAX_DEPTH) return FORMAL_ERR_PARENT;
        if (p->parent_id == 0) {
            if (p->depth != 0) return FORMAL_ERR_PARENT;
        } else {
            const RsiProposal* parent = rsi_loop_get(loop, p->parent_id);
            if (!parent || parent->id >= p->id ||
                p->depth != parent->depth + 1)
                return FORMAL_ERR_PARENT;
        }
        if ((p->sandbox_recorded != 0 && p->sandbox_recorded != 1) ||
            (p->evaluation_recorded != 0 && p->evaluation_recorded != 1))
            return FORMAL_ERR_GATE;
        if (p->sandbox_recorded) {
            const RsiSandboxRecord* s = &p->sandbox;
            if ((s->build_pass != 0 && s->build_pass != 1) ||
                (s->test_pass != 0 && s->test_pass != 1) ||
                (s->sanitizer_pass != 0 && s->sanitizer_pass != 1) ||
                !text_ok(s->candidate_digest, RSI_LOOP_DIGEST_MAX) ||
                strcmp(s->candidate_digest, p->candidate_digest) != 0)
                return FORMAL_ERR_GATE;
        }
        if (p->evaluation_recorded) {
            const RsiEvaluationRecord* e = &p->evaluation;
            if (!isfinite(e->baseline_score) ||
                !isfinite(e->candidate_score) ||
                e->heldout_samples < 0 || e->regressions < 0 ||
                e->abstentions < 0)
                return FORMAL_ERR_GATE;
        }
        /* Stage gates: each stage must carry the evidence that
         * alone entitles a proposal to stand there. */
        int sandbox_gate = !p->bar.require_sandbox_pass ||
                           (p->sandbox_recorded &&
                            sandbox_passed(&p->sandbox));
        switch (p->stage) {
            case RSI_STAGE_PROPOSED:
                /* A passing sandbox moves the stage; standing at
                 * PROPOSED with one recorded is inconsistent. A
                 * failing sandbox legitimately stays here. */
                if (p->evaluation_recorded ||
                    (p->sandbox_recorded && sandbox_passed(&p->sandbox)))
                    return FORMAL_ERR_GATE;
                break;
            case RSI_STAGE_SANDBOX_VERIFIED:
                if (!p->sandbox_recorded ||
                    !sandbox_passed(&p->sandbox) ||
                    p->evaluation_recorded)
                    return FORMAL_ERR_GATE;
                break;
            case RSI_STAGE_EVALUATED_PASS:
            case RSI_STAGE_PROMOTED:
            case RSI_STAGE_ROLLED_BACK:
                if (!sandbox_gate || !p->evaluation_recorded ||
                    !evaluation_passes(p))
                    return FORMAL_ERR_GATE;
                break;
            case RSI_STAGE_EVALUATED_FAIL:
                if (!sandbox_gate || !p->evaluation_recorded ||
                    evaluation_passes(p))
                    return FORMAL_ERR_GATE;
                break;
            case RSI_STAGE_REJECTED:
                /* Rejection is always available pre-promotion; an
                 * evaluated-pass record may precede it, nothing
                 * stronger may. */
                if (p->evaluation_recorded && !sandbox_gate)
                    return FORMAL_ERR_GATE;
                break;
        }
    }

    /* Ledger: append-only chain per proposal — seq 1..n, first
     * entry is creation, each step legal and continuous, and the
     * chain ends exactly at the proposal's current stage. A stage
     * with no ledger path to it is a bypass, however plausible. */
    for (int i = 0; i < loop->ledger_count; i++) {
        const RsiLedgerEntry* e = &loop->ledger[i];
        if (e->seq != (long)i + 1) return FORMAL_ERR_LEDGER;
        if (!rsi_loop_get(loop, e->proposal_id)) return FORMAL_ERR_LEDGER;
        if (!formal_rsi_transition_legal(e->from_stage, e->to_stage))
            return FORMAL_ERR_LEDGER;
    }
    for (int i = 0; i < loop->proposal_count; i++) {
        const RsiProposal* p = &loop->proposals[i];
        int seen = 0;
        RsiStage at = RSI_STAGE_PROPOSED;
        for (int j = 0; j < loop->ledger_count; j++) {
            const RsiLedgerEntry* e = &loop->ledger[j];
            if (e->proposal_id != p->id) continue;
            if (!seen) {
                if (e->from_stage != RSI_STAGE_PROPOSED ||
                    e->to_stage != RSI_STAGE_PROPOSED)
                    return FORMAL_ERR_LEDGER;
            } else if (e->from_stage != at) {
                return FORMAL_ERR_LEDGER;
            }
            seen = 1;
            at = e->to_stage;
        }
        if (!seen || at != p->stage) return FORMAL_ERR_LEDGER;
    }
    return FORMAL_OK;
}

const char* formal_violation_name(FormalViolation v) {
    switch (v) {
        case FORMAL_OK: return "ok";
        case FORMAL_ERR_NULL: return "null";
        case FORMAL_ERR_COUNT: return "count";
        case FORMAL_ERR_ID: return "id";
        case FORMAL_ERR_TEXT: return "text";
        case FORMAL_ERR_STATUS: return "status";
        case FORMAL_ERR_BASIS: return "basis";
        case FORMAL_ERR_CONFIDENCE: return "confidence";
        case FORMAL_ERR_INTERVAL: return "interval";
        case FORMAL_ERR_DUPLICATE: return "duplicate";
        case FORMAL_ERR_EVIDENCE: return "evidence";
        case FORMAL_ERR_EDGE: return "edge";
        case FORMAL_ERR_BAR: return "bar";
        case FORMAL_ERR_PARENT: return "parent";
        case FORMAL_ERR_GATE: return "gate";
        case FORMAL_ERR_LEDGER: return "ledger";
    }
    return "unknown";
}
