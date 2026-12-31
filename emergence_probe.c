#include "emergence_probe.h"
#include "memory_safety.h"

#include "knowledge_graph.h"
#include "reasoning.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifndef _WIN32
#include <unistd.h>
#endif

static uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

static double uniform01(uint64_t seed, int replicate, int edge_index) {
    uint64_t h = splitmix64(seed ^ ((uint64_t)(uint32_t)replicate << 32) ^
                            (uint64_t)(uint32_t)edge_index);
    return (double)(h >> 11) / 9007199254740992.0; /* [0,1) */
}

EmergenceProbeConfig emergence_probe_default_config(void) {
    EmergenceProbeConfig c;
    memset(&c, 0, sizeof(c));
    c.seed = 0xE17E57ULL;
    c.node_count = 64;
    c.density_steps = 11;
    c.min_density = 0.0;
    c.max_density = 1.0;
    c.replicates = 8;
    c.query_span = 8;
    c.max_jump = 4;
    c.confidence = 0.95f;
    c.candidate_min_derivative = 0.5;
    c.candidate_min_excess = 0.05;
    return c;
}

static int config_valid(const EmergenceProbeConfig* c) {
    if (!c) return 0;
    if (c->node_count < 16 || c->node_count > EMERGENCE_PROBE_MAX_NODES)
        return 0;
    if (c->density_steps < 3 ||
        c->density_steps > EMERGENCE_PROBE_MAX_POINTS)
        return 0;
    if (!isfinite(c->min_density) || !isfinite(c->max_density) ||
        c->min_density < 0.0 || c->max_density > 1.0 ||
        !(c->min_density < c->max_density))
        return 0;
    if (c->replicates < 1 || c->replicates > 32) return 0;
    if (c->query_span < 2 || c->query_span > 32 ||
        c->query_span >= c->node_count)
        return 0;
    if (c->max_jump < 1 || c->max_jump > 8 || c->max_jump >= c->query_span)
        return 0;
    if (!isfinite(c->confidence) || c->confidence <= 0.0f ||
        c->confidence > 1.0f)
        return 0;
    if (!isfinite(c->candidate_min_derivative) ||
        c->candidate_min_derivative < 0.0 ||
        !isfinite(c->candidate_min_excess) ||
        c->candidate_min_excess < 0.0)
        return 0;
    int queries = c->replicates * (c->node_count - c->query_span);
    if (queries < EMERGENCE_PROBE_MIN_QUERIES_PER_POINT) return 0;
    long edges = 0;
    for (int d = 1; d <= c->max_jump; d++) edges += c->node_count - d;
    if (edges <= 0 || edges > KG_MAX_ASSERTIONS) return 0;
    return 1;
}

static void node_name(int i, char* buf, size_t n) {
    /* n000..n255, fits Assertion subject/object. */
    if (n < 8) return;
    buf[0] = 'n';
    buf[1] = (char)('0' + (i / 100) % 10);
    buf[2] = (char)('0' + (i / 10) % 10);
    buf[3] = (char)('0' + i % 10);
    buf[4] = '\0';
}

/* Seed the synthetic ground-truth edges as ACCEPTED. Truth
 * hardening: kg_assert_add always stores PROPOSED, so the one
 * legitimate path for explicitly-ACCEPTED records is a
 * current-format (KG v2) load -- exactly like assertions accepted
 * before being written to disk. The probe graph is synthetic
 * fixture ground truth (see header), never learned knowledge. */
static int seed_edges(const int* froms, const int* tos, int count,
                      float confidence) {
    if (count == 0) return 0;
    char path[] = "emergence_probe_seed_XXXXXX";
    FILE* f = NULL;
#ifdef _WIN32
    f = fopen(path, "w");
    if (!f) return -1;
#else
    int fd = mkstemp(path);
    if (fd < 0) return -1;
    f = fdopen(fd, "w");
    if (!f) {
        (void)close(fd);
        (void)unlink(path);
        return -1;
    }
#endif
    int ok = fprintf(f, "# AGI-KG 2\n") >= 0;
    for (int i = 0; ok && i < count; i++) {
        char subject[8], object[8];
        node_name(froms[i], subject, sizeof(subject));
        node_name(tos[i], object, sizeof(object));
        ok = fprintf(f,
                     "%d\t%s\tcauses\t%s\t%d\t%d\temergence-probe\t"
                     "synthetic\t-1\t%.9g\t%d\t%lld\t%lld\t-1\t-1\t"
                     "0,0,0,0\t\t\n",
                     800000 + i, subject, object,
                     (int)ASSERT_INTERPRETIVE, (int)SRC_SYSTEM_SEED,
                     (double)confidence, (int)ASSERT_ACCEPTED,
                     (long long)time(NULL),
                     (long long)time(NULL)) >= 0;
    }
    if (fclose(f) != 0) ok = 0;
    if (ok && kg_load(path) != 1) ok = 0;
    (void)remove(path);
    return ok ? 0 : -1;
}

/* One replicate at one density. perm==NULL: latent graph; otherwise
 * shuffled-label null (same edges, labels permuted). Accumulates
 * into the point's found/abstained/strength sums via out-params. */
static int run_replicate(const EmergenceProbeConfig* c, double density,
                         int replicate, const int* perm, int* edge_count,
                         int* found, int* abstained, double* strength_sum,
                         double* found_strength_sum, long* hops_sum) {
    kg_cleanup();
    if (kg_init() != 0) return -1;
    int edge_index = 0;
    *edge_count = 0;
    int froms[EMERGENCE_PROBE_MAX_NODES * 8];
    int tos[EMERGENCE_PROBE_MAX_NODES * 8];
    for (int i = 0; i < c->node_count; i++) {
        for (int d = 1; d <= c->max_jump && i + d < c->node_count; d++) {
            int idx = edge_index++;
            if (uniform01(c->seed, replicate, idx) >= density) continue;
            froms[*edge_count] = perm ? perm[i] : i;
            tos[*edge_count] = perm ? perm[i + d] : i + d;
            (*edge_count)++;
        }
    }
    if (seed_edges(froms, tos, *edge_count, c->confidence) != 0)
        return -1;
    for (int i = 0; i + c->query_span < c->node_count; i++) {
        char subject[8], object[8];
        node_name(i, subject, sizeof(subject));
        node_name(i + c->query_span, object, sizeof(object));
        ReasoningState r;
        reasoning_init(&r);
        ReasoningChainAnswer ans;
        if (reasoning_consult_chain(&r, subject, "causes", object,
                                    REASONING_CHAIN_MAX_HOPS, &ans) != 0)
            return -1;
        if (ans.found) {
            (*found)++;
            *strength_sum += ans.strength;
            *found_strength_sum += ans.strength;
            *hops_sum += ans.hop_count;
        } else {
            (*abstained)++;
        }
    }
    return 0;
}

int emergence_probe_run(const EmergenceProbeConfig* config,
                        EmergenceProbeResult* out) {
    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    out->crossover_index = -1;
    if (!config_valid(config)) return -1;
    const EmergenceProbeConfig* c = config;
    int queries_per_replicate = c->node_count - c->query_span;

    for (int step = 0; step < c->density_steps; step++) {
        double density = c->min_density +
            (c->max_density - c->min_density) * step /
                (c->density_steps - 1);
        EmergenceProbePoint* p = &out->points[step];
        p->density = density;
        p->query_count = c->replicates * queries_per_replicate;
        double strength_sum = 0.0, found_strength_sum = 0.0;
        double null_strength_sum = 0.0;
        long hops_sum = 0;
        int null_found = 0, null_abstained = 0;
        long edge_total = 0;

        for (int rep = 0; rep < c->replicates; rep++) {
            int edges = 0;
            if (run_replicate(c, density, rep, NULL, &edges, &p->found,
                              &p->abstained, &strength_sum,
                              &found_strength_sum, &hops_sum) != 0) {
                kg_cleanup();
                memset(out, 0, sizeof(*out));
                out->crossover_index = -1;
                return -1;
            }
            edge_total += edges;

            /* Shuffled-label null: Fisher-Yates, seeded per replicate,
             * identical across densities (nested coupling kept). */
            int perm[EMERGENCE_PROBE_MAX_NODES];
            for (int i = 0; i < c->node_count; i++) perm[i] = i;
            uint64_t rng = splitmix64(c->seed ^ 0x5EED5EEDULL ^
                                      ((uint64_t)(uint32_t)rep << 32));
            for (int i = c->node_count - 1; i > 0; i--) {
                rng = splitmix64(rng);
                int j = (int)(rng % (uint64_t)(i + 1));
                int tmp = perm[i];
                perm[i] = perm[j];
                perm[j] = tmp;
            }
            int null_edges = 0, dummy_found = 0, dummy_abstained = 0;
            double dummy_fs = 0.0;
            long dummy_hops = 0;
            /* Count null found/abstained separately; strength only. */
            dummy_found = null_found;
            dummy_abstained = null_abstained;
            if (run_replicate(c, density, rep, perm, &null_edges,
                              &dummy_found, &dummy_abstained,
                              &null_strength_sum, &dummy_fs,
                              &dummy_hops) != 0 ||
                null_edges != edges) {
                kg_cleanup();
                memset(out, 0, sizeof(*out));
                out->crossover_index = -1;
                return -1;
            }
            null_found = dummy_found;
            null_abstained = dummy_abstained;
        }

        p->edge_count = (int)(edge_total / c->replicates);
        p->found_rate = (double)p->found / p->query_count;
        p->abstention_rate = (double)p->abstained / p->query_count;
        p->mean_strength = strength_sum / p->query_count;
        p->mean_found_strength =
            p->found ? found_strength_sum / p->found : 0.0;
        p->mean_hops_found = p->found ? (double)hops_sum / p->found : 0.0;
        p->null_found_rate = (double)null_found / p->query_count;
        p->null_abstention_rate = (double)null_abstained / p->query_count;
        p->null_mean_strength = null_strength_sum / p->query_count;
        p->excess_mean_strength = p->mean_strength - p->null_mean_strength;
    }
    out->point_count = c->density_steps;
    kg_cleanup(); /* leave store empty, per header contract */

    double best = 0.0;
    int best_index = -1;
    for (int i = 1; i < out->point_count; i++) {
        double dd = out->points[i].density - out->points[i - 1].density;
        double deriv = (out->points[i].mean_strength -
                        out->points[i - 1].mean_strength) / dd;
        if (deriv > best) {
            best = deriv;
            best_index = i;
        }
    }
    out->max_derivative = best;
    out->crossover_index = best_index;
    if (best_index >= 0) {
        out->crossover_density = out->points[best_index].density;
        out->candidate =
            best >= c->candidate_min_derivative &&
            out->points[best_index].excess_mean_strength >=
                c->candidate_min_excess;
    }
    return 0;
}

int emergence_probe_write_csv(const EmergenceProbeResult* result, FILE* out) {
    if (!result || !out || result->point_count < 0 ||
        result->point_count > EMERGENCE_PROBE_MAX_POINTS)
        return -1;
    if (fprintf(out,
                "density,edge_count,query_count,found,abstained,"
                "found_rate,abstention_rate,mean_strength,"
                "mean_found_strength,mean_hops_found,null_found_rate,"
                "null_abstention_rate,null_mean_strength,"
                "excess_mean_strength\n") < 0)
        return -1;
    for (int i = 0; i < result->point_count; i++) {
        const EmergenceProbePoint* p = &result->points[i];
        if (fprintf(out,
                    "%.6f,%d,%d,%d,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,"
                    "%.6f,%.6f,%.6f\n",
                    p->density, p->edge_count, p->query_count, p->found,
                    p->abstained, p->found_rate, p->abstention_rate,
                    p->mean_strength, p->mean_found_strength,
                    p->mean_hops_found, p->null_found_rate,
                    p->null_abstention_rate, p->null_mean_strength,
                    p->excess_mean_strength) < 0)
            return -1;
    }
    return 0;
}
