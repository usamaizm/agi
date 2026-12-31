#include "causal_discovery.h"

#include <string.h>

void causal_data_init(CausalData* data) {
    if (data) memset(data, 0, sizeof(*data));
}

int causal_add_variable(CausalData* data, const char* name, size_t* id_out) {
    if (!data || !name || !name[0]) return CAUSAL_ERR_INVALID;
    size_t len = strlen(name);
    if (len >= CAUSAL_NAME_MAX) return CAUSAL_ERR_RANGE;
    for (size_t i = 0; i < data->var_count; i++) {
        if (strcmp(data->vars[i].name, name) == 0)
            return CAUSAL_ERR_DUPLICATE;
    }
    if (data->var_count >= CAUSAL_MAX_VARS) return CAUSAL_ERR_FULL;
    /* Samples recorded before this variable existed carry an implicit
     * 0 for it; that would fabricate data, so variables come first. */
    if (data->sample_count > 0) return CAUSAL_ERR_INVALID;
    memcpy(data->vars[data->var_count].name, name, len + 1);
    if (id_out) *id_out = data->var_count;
    data->var_count++;
    return CAUSAL_OK;
}

int causal_record(CausalData* data, uint32_t mask, CausalRegime regime,
                  uint8_t target) {
    if (!data || data->var_count == 0) return CAUSAL_ERR_INVALID;
    if (data->var_count < 32 && (mask >> data->var_count) != 0)
        return CAUSAL_ERR_RANGE;
    if (regime == CAUSAL_REGIME_OBSERVE) {
        if (target != CAUSAL_NO_TARGET) return CAUSAL_ERR_INVALID;
    } else if (regime == CAUSAL_REGIME_INTERVENE) {
        if (target >= data->var_count) return CAUSAL_ERR_RANGE;
    } else {
        return CAUSAL_ERR_INVALID;
    }
    if (data->sample_count >= CAUSAL_MAX_SAMPLES) return CAUSAL_ERR_FULL;
    CausalSample* s = &data->samples[data->sample_count++];
    s->mask = mask;
    s->regime = (uint8_t)regime;
    s->target = target;
    return CAUSAL_OK;
}

static int bit_of(uint32_t mask, size_t var) {
    return (int)((mask >> var) & 1u);
}

/* Effect P(j=1|i=1)-P(j=1|i=0) in per mille over observational
 * samples, optionally within stratum k==kval (k<0: unconditional).
 * Returns false when any required cell is below its floor: that is
 * abstention, never evidence of independence. */
static bool obs_effect(const CausalData* data, size_t i, size_t j, int k,
                       int kval, size_t min_cell, size_t min_side,
                       int* effect_out, size_t* support_out) {
    size_t n[2] = {0, 0}; /* samples with i=0 / i=1 */
    size_t y[2] = {0, 0}; /* of those, j=1 */
    for (size_t s = 0; s < data->sample_count; s++) {
        const CausalSample* sm = &data->samples[s];
        if (sm->regime != CAUSAL_REGIME_OBSERVE) continue;
        if (k >= 0 && bit_of(sm->mask, (size_t)k) != kval) continue;
        int iv = bit_of(sm->mask, i);
        int jv = bit_of(sm->mask, j);
        n[iv]++;
        y[iv] += (size_t)jv;
    }
    /* Support is required on both i sides, not in every cell: a
     * zero cell is strong evidence (deterministic relation), not
     * missing data. */
    size_t floor_side = k < 0 && min_cell > min_side ? min_cell : min_side;
    if (n[0] < floor_side || n[1] < floor_side) return false;
    int p1 = (int)((y[1] * 1000u) / n[1]);
    int p0 = (int)((y[0] * 1000u) / n[0]);
    *effect_out = p1 - p0;
    *support_out = n[0] + n[1];
    return true;
}

/* Interventional effect P(j=1|do(i=1))-P(j=1|do(i=0)), per mille.
 * Only samples whose regime intervened on i count; observational
 * samples and interventions on other variables never leak in. */
static bool do_effect(const CausalData* data, size_t i, size_t j,
                      size_t min_arm, int* effect_out,
                      size_t* support_out) {
    size_t n[2] = {0, 0};
    size_t y[2] = {0, 0};
    for (size_t s = 0; s < data->sample_count; s++) {
        const CausalSample* sm = &data->samples[s];
        if (sm->regime != CAUSAL_REGIME_INTERVENE || sm->target != i)
            continue;
        int iv = bit_of(sm->mask, i);
        n[iv]++;
        y[iv] += (size_t)bit_of(sm->mask, j);
    }
    if (n[0] < min_arm || n[1] < min_arm) return false;
    int p1 = (int)((y[1] * 1000u) / n[1]);
    int p0 = (int)((y[0] * 1000u) / n[0]);
    *effect_out = p1 - p0;
    *support_out = n[0] + n[1];
    return true;
}

static int iabs(int v) { return v < 0 ? -v : v; }

/* Reachability over currently directed edges, for cycle conflicts. */
static bool reaches(const CausalEdge* edges, size_t count, size_t from,
                    size_t to) {
    bool seen[CAUSAL_MAX_VARS] = {false};
    size_t stack[CAUSAL_MAX_VARS];
    size_t sp = 0;
    stack[sp++] = from;
    seen[from] = true;
    while (sp > 0) {
        size_t cur = stack[--sp];
        if (cur == to) return true;
        for (size_t e = 0; e < count; e++) {
            if (!edges[e].directed || edges[e].from != cur) continue;
            if (!seen[edges[e].to]) {
                seen[edges[e].to] = true;
                stack[sp++] = edges[e].to;
            }
        }
    }
    return false;
}

int causal_discover(const CausalData* data, const CausalConfig* config,
                    CausalEdge* out, size_t cap, CausalReport* report) {
    if (!data || !config || !report) return CAUSAL_ERR_INVALID;
    if (config->min_effect_permille <= 0 ||
        config->min_effect_permille > 1000 || config->min_cell == 0 ||
        config->min_stratum == 0 || config->min_arm == 0)
        return CAUSAL_ERR_INVALID;
    if (data->var_count < 2) return CAUSAL_ERR_INVALID;
    if (cap > 0 && !out) return CAUSAL_ERR_INVALID;

    CausalReport rep;
    memset(&rep, 0, sizeof(rep));
    for (size_t s = 0; s < data->sample_count; s++) {
        if (data->samples[s].regime == CAUSAL_REGIME_OBSERVE)
            rep.observational_samples++;
        else
            rep.interventional_samples++;
    }

    /* Skeleton state per unordered pair. */
    bool adjacent[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{false}};
    bool tested[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{false}};
    int separator[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS];
    int assoc_effect[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{0}};
    size_t assoc_support[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{0}};
    for (size_t i = 0; i < CAUSAL_MAX_VARS; i++)
        for (size_t j = 0; j < CAUSAL_MAX_VARS; j++) separator[i][j] = -1;

    size_t n = data->var_count;
    for (size_t i = 0; i < n; i++) {
        for (size_t j = i + 1; j < n; j++) {
            rep.pairs_tested++;
            int effect;
            size_t support;
            if (!obs_effect(data, i, j, -1, 0, config->min_cell,
                            config->min_stratum, &effect, &support)) {
                rep.pairs_abstained++;
                continue;
            }
            tested[i][j] = tested[j][i] = true;
            if (iabs(effect) < config->min_effect_permille) continue;
            /* Order-1 separation: one third variable explaining the
             * association in both strata removes the pair. */
            int sep = -1;
            for (size_t k = 0; k < n && sep < 0; k++) {
                if (k == i || k == j) continue;
                bool vanishes = true;
                for (int kval = 0; kval < 2; kval++) {
                    int ce;
                    size_t cs;
                    if (!obs_effect(data, i, j, (int)k, kval, 0,
                                    config->min_stratum, &ce, &cs) ||
                        iabs(ce) >= config->min_effect_permille) {
                        vanishes = false;
                        break;
                    }
                }
                if (vanishes) sep = (int)k;
            }
            if (sep >= 0) {
                separator[i][j] = separator[j][i] = sep;
                rep.pairs_separated++;
                continue;
            }
            adjacent[i][j] = adjacent[j][i] = true;
            assoc_effect[i][j] = assoc_effect[j][i] = effect;
            assoc_support[i][j] = assoc_support[j][i] = support;
        }
    }

    CausalEdge edges[CAUSAL_MAX_EDGES];
    size_t count = 0;

    /* Intervention first: it can create a directed edge with no
     * observational association, and refute an observational one.
     * A null do(i) result refutes only i->j, never the pair: the
     * association may be reverse causation. The pair is refuted
     * only when both directions were intervened on and neither
     * moved the other (latent confounding made visible). */
    bool decided[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{false}};
    bool do_tested[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{false}};
    int do_eff[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{0}};
    size_t do_sup[CAUSAL_MAX_VARS][CAUSAL_MAX_VARS] = {{0}};
    for (size_t i = 0; i < n; i++)
        for (size_t j = 0; j < n; j++) {
            if (i == j) continue;
            do_tested[i][j] = do_effect(data, i, j, config->min_arm,
                                        &do_eff[i][j], &do_sup[i][j]);
        }
    for (size_t a = 0; a < n; a++) {
        for (size_t b = a + 1; b < n; b++) {
            bool pos_ab = do_tested[a][b] &&
                iabs(do_eff[a][b]) >= config->min_effect_permille;
            bool pos_ba = do_tested[b][a] &&
                iabs(do_eff[b][a]) >= config->min_effect_permille;
            if (!pos_ab && !pos_ba) {
                if (adjacent[a][b] && do_tested[a][b] && do_tested[b][a]) {
                    decided[a][b] = true;
                    adjacent[a][b] = adjacent[b][a] = false;
                    rep.refuted_by_intervention++;
                }
                continue;
            }
            decided[a][b] = true;
            size_t src = pos_ab ? a : b;
            size_t dst = pos_ab ? b : a;
            CausalEdge* e = &edges[count++];
            memset(e, 0, sizeof(*e));
            e->from = (uint8_t)src;
            e->to = (uint8_t)dst;
            e->directed = true;
            e->status = CAUSAL_EDGE_PROPOSED;
            e->evidence = CAUSAL_EVIDENCE_INTERVENTION;
            e->effect_permille = do_eff[src][dst];
            e->support = do_sup[src][dst];
            e->separator = -1;
            if (pos_ab && pos_ba) {
                /* Feedback or a regime artifact: propose the pair,
                 * orient neither way, flag the conflict. */
                e->conflict = true;
                e->directed = false;
                e->from = (uint8_t)a;
                e->to = (uint8_t)b;
            } else if (reaches(edges, count - 1, dst, src)) {
                e->conflict = true;
                e->directed = false;
                e->from = (uint8_t)a;
                e->to = (uint8_t)b;
            }
        }
    }

    /* Observational skeleton edges not decided by intervention. */
    for (size_t i = 0; i < n; i++) {
        for (size_t j = i + 1; j < n; j++) {
            if (!adjacent[i][j] || decided[i][j]) continue;
            CausalEdge* e = &edges[count++];
            memset(e, 0, sizeof(*e));
            e->from = (uint8_t)i;
            e->to = (uint8_t)j;
            e->directed = false;
            e->status = CAUSAL_EDGE_PROPOSED;
            e->evidence = CAUSAL_EVIDENCE_ASSOCIATION;
            e->effect_permille = iabs(assoc_effect[i][j]);
            e->support = assoc_support[i][j];
            e->separator = -1;
        }
    }

    /* V-structure orientation over observational edges: i - k - j,
     * i and j non-adjacent (and actually tested, not abstained), and
     * k not their separator, proposes i->k and j->k. */
    for (size_t k = 0; k < n; k++) {
        for (size_t i = 0; i < n; i++) {
            if (i == k || !adjacent[i][k]) continue;
            for (size_t j = i + 1; j < n; j++) {
                if (j == k || !adjacent[j][k]) continue;
                if (adjacent[i][j] || !tested[i][j]) continue;
                if (separator[i][j] == (int)k) continue;
                for (int side = 0; side < 2; side++) {
                    size_t src = side == 0 ? i : j;
                    for (size_t e = 0; e < count; e++) {
                        CausalEdge* ed = &edges[e];
                        if (ed->directed ||
                            ed->evidence != CAUSAL_EVIDENCE_ASSOCIATION)
                            continue;
                        size_t a = ed->from, b = ed->to;
                        if (!((a == src && b == k) || (a == k && b == src)))
                            continue;
                        if (reaches(edges, count, k, src)) {
                            ed->conflict = true;
                            continue;
                        }
                        ed->from = (uint8_t)src;
                        ed->to = (uint8_t)k;
                        ed->directed = true;
                        ed->evidence = CAUSAL_EVIDENCE_V_STRUCTURE;
                        ed->separator = (int)k;
                    }
                }
            }
        }
    }

    /* Sort by (from, to) for a deterministic report. */
    for (size_t a = 1; a < count; a++) {
        CausalEdge tmp = edges[a];
        size_t b = a;
        while (b > 0 && (edges[b - 1].from > tmp.from ||
                         (edges[b - 1].from == tmp.from &&
                          edges[b - 1].to > tmp.to))) {
            edges[b] = edges[b - 1];
            b--;
        }
        edges[b] = tmp;
    }

    rep.edges_proposed = count;
    for (size_t e = 0; e < count; e++) {
        if (edges[e].directed)
            rep.edges_directed++;
        else
            rep.edges_undirected++;
        if (edges[e].conflict) rep.edges_conflicted++;
    }

    if (count > cap) return CAUSAL_ERR_FULL;
    if (count > 0) memcpy(out, edges, count * sizeof(*out));
    *report = rep;
    return CAUSAL_OK;
}
