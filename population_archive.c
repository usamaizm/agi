#include "population_archive.h"

#include <math.h>
#include <string.h>

static int finite(double v) { return isfinite(v) != 0; }

static size_t cell_index(const double descriptor[2]) {
    size_t x = (size_t)(descriptor[0] * (double)POPARCH_GRID);
    size_t y = (size_t)(descriptor[1] * (double)POPARCH_GRID);
    if (x >= POPARCH_GRID) x = POPARCH_GRID - 1; /* descriptor == 1.0 */
    if (y >= POPARCH_GRID) y = POPARCH_GRID - 1;
    return y * POPARCH_GRID + x;
}

static int valid_candidate(const PoparchArchive *archive, size_t island,
                           const char *id, const double descriptor[2],
                           double score, double epsilon) {
    size_t len;
    if (!archive || archive->island_count == 0 ||
        archive->island_count > POPARCH_MAX_ISLANDS)
        return 0;
    if (island >= archive->island_count || !id || !descriptor) return 0;
    len = strlen(id);
    if (len == 0 || len >= POPARCH_ID_MAX) return 0;
    if (!finite(descriptor[0]) || !finite(descriptor[1]) ||
        descriptor[0] < 0.0 || descriptor[0] > 1.0 ||
        descriptor[1] < 0.0 || descriptor[1] > 1.0)
        return 0;
    if (!finite(score) || !finite(epsilon) || epsilon < 0.0) return 0;
    return 1;
}

PoparchStatus poparch_init(PoparchArchive *archive, size_t island_count) {
    if (!archive || island_count == 0 || island_count > POPARCH_MAX_ISLANDS)
        return POPARCH_ERR_INVALID;
    memset(archive, 0, sizeof(*archive));
    archive->island_count = island_count;
    return POPARCH_OK;
}

PoparchStatus poparch_offer(PoparchArchive *archive, size_t island,
                            const char *id, const double descriptor[2],
                            double score, unsigned int generation,
                            double epsilon, PoparchOutcome *outcome) {
    PoparchEntry *cell;
    PoparchOutcome result;
    if (!valid_candidate(archive, island, id, descriptor, score, epsilon))
        return POPARCH_ERR_INVALID;
    cell = &archive->cells[island][cell_index(descriptor)];
    if (!cell->occupied) {
        result = POPARCH_INSERTED;
        archive->inserted++;
        archive->entries++;
    } else if (score > cell->score + epsilon) {
        result = POPARCH_REPLACED;
        archive->replaced++;
    } else {
        result = POPARCH_REJECTED;
        archive->rejected++;
        if (outcome) *outcome = result;
        return POPARCH_OK;
    }
    memset(cell, 0, sizeof(*cell));
    memcpy(cell->id, id, strlen(id) + 1);
    cell->descriptor[0] = descriptor[0];
    cell->descriptor[1] = descriptor[1];
    cell->score = score;
    cell->generation = generation;
    cell->occupied = 1;
    if (outcome) *outcome = result;
    return POPARCH_OK;
}

PoparchStatus poparch_migrate(PoparchArchive *archive, size_t src_island,
                              size_t dst_island, double epsilon,
                              PoparchOutcome *outcome) {
    const PoparchEntry *best = NULL;
    size_t i;
    if (!archive || archive->island_count == 0 ||
        archive->island_count > POPARCH_MAX_ISLANDS ||
        src_island >= archive->island_count ||
        dst_island >= archive->island_count || src_island == dst_island ||
        !finite(epsilon) || epsilon < 0.0)
        return POPARCH_ERR_INVALID;
    for (i = 0; i < POPARCH_CELLS_PER_ISLAND; i++) {
        const PoparchEntry *e = &archive->cells[src_island][i];
        if (e->occupied && (!best || e->score > best->score)) best = e;
    }
    if (!best) return POPARCH_ERR_EMPTY;
    archive->migrations++;
    /* Copy out first: offer may write into the destination island,
     * never the source, but the elite must survive verbatim. */
    {
        PoparchEntry elite = *best;
        return poparch_offer(archive, dst_island, elite.id, elite.descriptor,
                             elite.score, elite.generation, epsilon, outcome);
    }
}

static unsigned int xorshift(unsigned int *state) {
    unsigned int x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

PoparchStatus poparch_select_parent(const PoparchArchive *archive,
                                    size_t island, size_t tournament,
                                    unsigned int *rng_state,
                                    PoparchEntry *out) {
    size_t occupied[POPARCH_CELLS_PER_ISLAND];
    size_t n = 0, i, t;
    const PoparchEntry *best = NULL;
    if (!archive || archive->island_count == 0 ||
        archive->island_count > POPARCH_MAX_ISLANDS ||
        island >= archive->island_count || tournament == 0 || !rng_state ||
        *rng_state == 0 || !out)
        return POPARCH_ERR_INVALID;
    for (i = 0; i < POPARCH_CELLS_PER_ISLAND; i++)
        if (archive->cells[island][i].occupied) occupied[n++] = i;
    if (n == 0) return POPARCH_ERR_EMPTY;
    for (t = 0; t < tournament; t++) {
        const PoparchEntry *e =
            &archive->cells[island][occupied[xorshift(rng_state) % n]];
        if (!best || e->score > best->score) best = e;
    }
    *out = *best;
    return POPARCH_OK;
}

double poparch_coverage(const PoparchArchive *archive, size_t island) {
    size_t occupied = 0, total, i, isl;
    if (!archive || archive->island_count == 0 ||
        archive->island_count > POPARCH_MAX_ISLANDS)
        return 0.0;
    if (island == POPARCH_MAX_ISLANDS) {
        total = archive->island_count * POPARCH_CELLS_PER_ISLAND;
        return (double)archive->entries / (double)total;
    }
    if (island >= archive->island_count) return 0.0;
    isl = island;
    for (i = 0; i < POPARCH_CELLS_PER_ISLAND; i++)
        if (archive->cells[isl][i].occupied) occupied++;
    return (double)occupied / (double)POPARCH_CELLS_PER_ISLAND;
}

double poparch_qd_score(const PoparchArchive *archive) {
    double sum = 0.0;
    size_t isl, i;
    if (!archive || archive->island_count > POPARCH_MAX_ISLANDS) return 0.0;
    for (isl = 0; isl < archive->island_count; isl++)
        for (i = 0; i < POPARCH_CELLS_PER_ISLAND; i++)
            if (archive->cells[isl][i].occupied)
                sum += archive->cells[isl][i].score;
    return sum;
}

PoparchStatus poparch_cascade_run(const PoparchStage *stages,
                                  size_t stage_count, PoparchEvalFn eval,
                                  void *ctx, PoparchCascadeResult *result) {
    size_t i;
    if (!stages || stage_count == 0 || stage_count > POPARCH_MAX_STAGES ||
        !eval || !result)
        return POPARCH_ERR_INVALID;
    for (i = 0; i < stage_count; i++) {
        if (!finite(stages[i].cost) || stages[i].cost < 0.0 ||
            !finite(stages[i].threshold))
            return POPARCH_ERR_INVALID;
        if (i > 0 && stages[i].cost < stages[i - 1].cost)
            return POPARCH_ERR_ORDER;
    }
    memset(result, 0, sizeof(*result));
    result->passed = 1;
    for (i = 0; i < stage_count; i++) {
        double score = eval(ctx, i);
        result->stages_run++;
        result->cost_spent += stages[i].cost;
        result->final_score = score;
        if (!finite(score) || score < stages[i].threshold) {
            size_t j;
            result->passed = 0;
            result->failed_stage = i;
            for (j = i + 1; j < stage_count; j++)
                result->cost_saved += stages[j].cost;
            return POPARCH_OK;
        }
    }
    return POPARCH_OK;
}

PoparchStatus poparch_export_emergence(const PoparchArchive *archive,
                                       double radius, PoparchNode *nodes,
                                       size_t node_cap, PoparchEdge *edges,
                                       size_t edge_cap,
                                       PoparchEmergenceFeed *feed) {
    size_t n = 0, e = 0, isl, i, a, b;
    size_t parent[POPARCH_MAX_ENTRIES];
    size_t comp_size[POPARCH_MAX_ENTRIES];
    size_t giant = 0;
    if (!archive || archive->island_count == 0 ||
        archive->island_count > POPARCH_MAX_ISLANDS || !finite(radius) ||
        radius < 0.0 || !nodes || !edges || !feed)
        return POPARCH_ERR_INVALID;
    if (archive->entries > node_cap) return POPARCH_ERR_INVALID;
    /* Count edges before writing anything, so a too-small edge
     * buffer fails with no partial export. */
    {
        double desc[POPARCH_MAX_ENTRIES][2];
        size_t m = 0;
        for (isl = 0; isl < archive->island_count; isl++)
            for (i = 0; i < POPARCH_CELLS_PER_ISLAND; i++)
                if (archive->cells[isl][i].occupied) {
                    desc[m][0] = archive->cells[isl][i].descriptor[0];
                    desc[m][1] = archive->cells[isl][i].descriptor[1];
                    m++;
                }
        for (a = 0; a < m; a++)
            for (b = a + 1; b < m; b++) {
                double dx = desc[a][0] - desc[b][0];
                double dy = desc[a][1] - desc[b][1];
                if (sqrt(dx * dx + dy * dy) <= radius) e++;
            }
        if (e > edge_cap) return POPARCH_ERR_INVALID;
    }
    for (isl = 0; isl < archive->island_count; isl++)
        for (i = 0; i < POPARCH_CELLS_PER_ISLAND; i++) {
            const PoparchEntry *entry = &archive->cells[isl][i];
            if (!entry->occupied) continue;
            memset(&nodes[n], 0, sizeof(nodes[n]));
            memcpy(nodes[n].id, entry->id, strlen(entry->id) + 1);
            nodes[n].descriptor[0] = entry->descriptor[0];
            nodes[n].descriptor[1] = entry->descriptor[1];
            nodes[n].score = entry->score;
            nodes[n].island = isl;
            parent[n] = n;
            comp_size[n] = 1;
            n++;
        }
    e = 0;
    for (a = 0; a < n; a++)
        for (b = a + 1; b < n; b++) {
            double dx = nodes[a].descriptor[0] - nodes[b].descriptor[0];
            double dy = nodes[a].descriptor[1] - nodes[b].descriptor[1];
            size_t ra, rb;
            if (sqrt(dx * dx + dy * dy) > radius) continue;
            edges[e].a = a;
            edges[e].b = b;
            e++;
            ra = a;
            while (parent[ra] != ra) ra = parent[ra];
            rb = b;
            while (parent[rb] != rb) rb = parent[rb];
            if (ra != rb) {
                parent[rb] = ra;
                comp_size[ra] += comp_size[rb];
            }
        }
    for (a = 0; a < n; a++) {
        size_t r = a;
        while (parent[r] != r) r = parent[r];
        if (comp_size[r] > giant) giant = comp_size[r];
    }
    memset(feed, 0, sizeof(*feed));
    feed->nodes = n;
    feed->edges = e;
    feed->giant_fraction = n ? (double)giant / (double)n : 0.0;
    feed->requires_sandbox = 1;
    feed->requires_heldout = 1;
    feed->promotes = 0;
    feed->knowledge_accepted = 0;
    return POPARCH_OK;
}
