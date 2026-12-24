#include "platonic.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond, msg)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            printf("FAIL: %s (line %d)\n", msg, __LINE__); \
            failures++;                                   \
        }                                                 \
    } while (0)

#define DIM 8
#define NKEYS 20

/* Deterministic pseudo-random source vectors. */
static unsigned long long rng_state = 88172645463325252ULL;
static double rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return ((double)(rng_state >> 11) / (double)(1ULL << 53)) * 2.0 - 1.0;
}

/* Known orthogonal transform: product of Givens rotations + a reflection. */
static double rot[DIM][DIM];
static void build_rotation(void) {
    for (int i = 0; i < DIM; i++)
        for (int j = 0; j < DIM; j++) rot[i][j] = (i == j) ? 1.0 : 0.0;
    const double angles[] = {0.7, -1.1, 0.3, 2.0, -0.5, 1.3};
    for (int k = 0; k < 6; k++) {
        int p = k % DIM, q = (k + 3) % DIM;
        double c = cos(angles[k]), s = sin(angles[k]);
        for (int i = 0; i < DIM; i++) {
            double a = rot[i][p], b = rot[i][q];
            rot[i][p] = c * a - s * b;
            rot[i][q] = s * a + c * b;
        }
    }
    for (int i = 0; i < DIM; i++) rot[i][0] = -rot[i][0]; /* reflection */
}

static void apply_rot(const double* in, double* out) {
    for (int j = 0; j < DIM; j++) {
        double s = 0.0;
        for (int i = 0; i < DIM; i++) s += in[i] * rot[i][j];
        out[j] = s;
    }
}

static void test_multiseed_alignment(void) {
    static PlatonicSpace src, dst;
    char keys[NKEYS][32];
    double vectors[NKEYS][DIM];
    const unsigned long long seeds[] = {
        1ULL, 7ULL, 42ULL, 99ULL, 2026ULL, 65537ULL, 0x123456789ULL,
        0x5eed5eedULL
    };
    double worst_aligned = 1.0;
    double strongest_identity = -1.0;

    for (size_t seed = 0; seed < sizeof(seeds) / sizeof(seeds[0]); seed++) {
        rng_state = seeds[seed];
        CHECK(platonic_space_init(&src, DIM) == PLATONIC_OK,
              "multi-seed init src");
        CHECK(platonic_space_init(&dst, DIM) == PLATONIC_OK,
              "multi-seed init dst");

        for (int k = 0; k < NKEYS; k++) {
            snprintf(keys[k], sizeof(keys[k]), "seed-%zu-concept-%02d", seed, k);
            for (int i = 0; i < DIM; i++) vectors[k][i] = rnd();
            CHECK(platonic_put(&src, keys[k], vectors[k]) == PLATONIC_OK,
                  "multi-seed put src");
            if (k < 16) {
                double rotated[DIM];
                apply_rot(vectors[k], rotated);
                CHECK(platonic_put(&dst, keys[k], rotated) == PLATONIC_OK,
                      "multi-seed put dst");
            }
        }

        const char* anchors[12];
        for (int k = 0; k < 12; k++) anchors[k] = keys[k];
        PlatonicAlignment alignment;
        PlatonicQuality quality;
        CHECK(platonic_align(&src, &dst, anchors, 12, &alignment, &quality) ==
                  PLATONIC_OK,
              "multi-seed align");

        double aligned_sum = 0.0;
        double identity_sum = 0.0;
        size_t held_out = 0;
        for (int k = 12; k < 16; k++) {
            double transformed[DIM];
            double aligned[DIM];
            double aligned_cosine = 0.0, identity_cosine = 0.0;
            apply_rot(vectors[k], transformed);
            CHECK(platonic_apply(&alignment, vectors[k], aligned) ==
                      PLATONIC_OK,
                  "multi-seed apply");
            CHECK(platonic_cosine(aligned, transformed, DIM,
                                  &aligned_cosine) == PLATONIC_OK,
                  "multi-seed aligned cosine");
            CHECK(platonic_cosine(vectors[k], transformed, DIM,
                                  &identity_cosine) == PLATONIC_OK,
                  "multi-seed identity cosine");
            aligned_sum += aligned_cosine;
            identity_sum += identity_cosine;
            held_out++;
        }

        if (held_out > 0) {
            double aligned_mean = aligned_sum / (double)held_out;
            double identity_mean = identity_sum / (double)held_out;
            if (aligned_mean < worst_aligned) worst_aligned = aligned_mean;
            if (identity_mean > strongest_identity) strongest_identity = identity_mean;
            CHECK(aligned_mean > 0.9999,
                  "multi-seed held-out alignment remains accurate");
            CHECK(aligned_mean > identity_mean + 0.1,
                  "multi-seed alignment beats identity control");
        }
    }

    printf("multi-seed alignment: seeds=%zu worst_aligned=%.6f "
           "strongest_identity_control=%.6f\n",
           sizeof(seeds) / sizeof(seeds[0]), worst_aligned, strongest_identity);
}

int main(void) {
    build_rotation();
    static PlatonicSpace src, dst;
    CHECK(platonic_space_init(&src, DIM) == PLATONIC_OK, "init src");
    CHECK(platonic_space_init(&dst, DIM) == PLATONIC_OK, "init dst");
    CHECK(platonic_space_init(&src, 0) == PLATONIC_ERR_INVALID, "dim 0");
    CHECK(platonic_space_init(&src, DIM) == PLATONIC_OK, "re-init src");

    char keys[NKEYS][32];
    double vecs[NKEYS][DIM];
    for (int k = 0; k < NKEYS; k++) {
        snprintf(keys[k], sizeof(keys[k]), "concept-%02d", k);
        for (int i = 0; i < DIM; i++) vecs[k][i] = rnd();
        CHECK(platonic_put(&src, keys[k], vecs[k]) == PLATONIC_OK, "put src");
        double rotated[DIM];
        apply_rot(vecs[k], rotated);
        /* dst holds only the first 16 concepts; 16..19 are dark there. */
        if (k < 16)
            CHECK(platonic_put(&dst, keys[k], rotated) == PLATONIC_OK,
                  "put dst");
    }

    /* Fail-closed inserts. */
    double zero[DIM] = {0};
    CHECK(platonic_put(&src, "zero", zero) == PLATONIC_ERR_INVALID, "zero");
    double nanv[DIM];
    for (int i = 0; i < DIM; i++) nanv[i] = 1.0;
    nanv[0] = NAN;
    CHECK(platonic_put(&src, "nan", nanv) == PLATONIC_ERR_INVALID, "nan");
    CHECK(platonic_put(&src, keys[0], vecs[0]) == PLATONIC_ERR_DUPLICATE,
          "duplicate");
    CHECK(platonic_get(&src, "missing") == NULL, "missing get");

    /* Stored vectors are normalized. */
    const double* stored = platonic_get(&src, keys[0]);
    double self_cos = 0.0;
    CHECK(stored && platonic_cosine(stored, vecs[0], DIM, &self_cos) ==
                        PLATONIC_OK &&
              self_cos > 0.999999,
          "normalized storage");

    /* Anchors: first 12 concepts. */
    const char* anchors[12];
    for (int k = 0; k < 12; k++) anchors[k] = keys[k];
    PlatonicAlignment align;
    PlatonicQuality quality;
    memset(&align, 0, sizeof(align));
    CHECK(platonic_align(&src, &dst, anchors, 12, &align, &quality) ==
              PLATONIC_OK,
          "align");
    printf("quality mean=%.6f min=%.6f rms=%.6f anchors=%zu\n",
           quality.mean_cosine, quality.min_cosine, quality.rms_residual,
           quality.anchors);
    CHECK(quality.mean_cosine > 0.9999, "mean cosine near 1");
    CHECK(quality.min_cosine > 0.999, "min cosine near 1");
    CHECK(quality.rms_residual < 0.01, "rms residual small");

    /* Recovered transform matches the known rotation on a held-out key. */
    double aligned[DIM], expect[DIM];
    CHECK(platonic_apply(&align, vecs[13], aligned) == PLATONIC_OK, "apply");
    apply_rot(vecs[13], expect);
    double c = 0.0;
    CHECK(platonic_cosine(aligned, expect, DIM, &c) == PLATONIC_OK &&
              c > 0.9999,
          "held-out rotation recovered");

    /* Fail-closed anchors: too few, missing, duplicate. */
    PlatonicAlignment untouched;
    memset(&untouched, 0xA5, sizeof(untouched));
    PlatonicAlignment copy = untouched;
    CHECK(platonic_align(&src, &dst, anchors, DIM - 1, &copy, NULL) ==
              PLATONIC_ERR_ANCHORS,
          "too few anchors");
    CHECK(memcmp(&copy, &untouched, sizeof(copy)) == 0,
          "out untouched on failure");
    const char* bad[12];
    for (int k = 0; k < 12; k++) bad[k] = anchors[k];
    bad[11] = "concept-99";
    CHECK(platonic_align(&src, &dst, bad, 12, &copy, NULL) ==
              PLATONIC_ERR_NOT_FOUND,
          "missing anchor");
    bad[11] = anchors[0];
    CHECK(platonic_align(&src, &dst, bad, 12, &copy, NULL) ==
              PLATONIC_ERR_ANCHORS,
          "duplicate anchor");

    /* Transplant a dark concept in; then it is no longer dark. */
    PlatonicProbe probe;
    CHECK(platonic_probe_dark(&src, &dst, &align, keys[17], 0.9, &probe) ==
              PLATONIC_OK,
          "probe dark");
    printf("dark probe %s nearest=%s cos=%.4f dark=%d\n", keys[17],
           probe.nearest_key, probe.nearest_cosine, (int)probe.dark);
    CHECK(probe.dark, "concept-17 dark in dst");
    CHECK(platonic_probe_dark(&src, &dst, &align, keys[3], 0.9, &probe) ==
                  PLATONIC_OK &&
              !probe.dark && strcmp(probe.nearest_key, keys[3]) == 0 &&
              probe.nearest_cosine > 0.999,
          "known concept lit, nearest is itself");

    /* Quality gate refuses transplant; good quality allows it. */
    PlatonicQuality poor = quality;
    poor.mean_cosine = 0.5;
    CHECK(platonic_transplant(&src, &dst, &align, &poor, 0.9, keys[17]) ==
              PLATONIC_ERR_QUALITY,
          "quality gate");
    CHECK(platonic_get(&dst, keys[17]) == NULL, "nothing inserted on gate");
    CHECK(platonic_transplant(&src, &dst, &align, &quality, 0.9, keys[17]) ==
              PLATONIC_OK,
          "transplant");
    CHECK(platonic_transplant(&src, &dst, &align, &quality, 0.9, keys[17]) ==
              PLATONIC_ERR_DUPLICATE,
          "transplant duplicate");
    CHECK(platonic_probe_dark(&src, &dst, &align, keys[17], 0.9, &probe) ==
                  PLATONIC_OK &&
              !probe.dark && strcmp(probe.nearest_key, keys[17]) == 0,
          "transplanted concept now lit");
    CHECK(platonic_transplant(&src, &dst, &align, &quality, 0.9, "nope") ==
              PLATONIC_ERR_NOT_FOUND,
          "transplant missing");

    /* Degenerate anchors (all same direction) are singular, fail closed. */
    static PlatonicSpace flat_src, flat_dst;
    platonic_space_init(&flat_src, DIM);
    platonic_space_init(&flat_dst, DIM);
    char fkeys[10][32];
    const char* fanchors[10];
    for (int k = 0; k < 10; k++) {
        snprintf(fkeys[k], sizeof(fkeys[k]), "flat-%d", k);
        double v[DIM] = {1, 0, 0, 0, 0, 0, 0, 0};
        platonic_put(&flat_src, fkeys[k], v);
        platonic_put(&flat_dst, fkeys[k], v);
        fanchors[k] = fkeys[k];
    }
    CHECK(platonic_align(&flat_src, &flat_dst, fanchors, 10, &copy, NULL) ==
              PLATONIC_ERR_SINGULAR,
          "degenerate anchors singular");

    /* Noisy anchors: quality drops honestly, still aligns. */
    static PlatonicSpace noisy;
    platonic_space_init(&noisy, DIM);
    for (int k = 0; k < 16; k++) {
        double rotated[DIM];
        apply_rot(vecs[k], rotated);
        for (int i = 0; i < DIM; i++) rotated[i] += 0.05 * rnd();
        platonic_put(&noisy, keys[k], rotated);
    }
    PlatonicQuality nq;
    CHECK(platonic_align(&src, &noisy, anchors, 12, &align, &nq) ==
              PLATONIC_OK,
          "noisy align");
    printf("noisy quality mean=%.6f min=%.6f rms=%.6f\n", nq.mean_cosine,
           nq.min_cosine, nq.rms_residual);
    CHECK(nq.mean_cosine > 0.95 && nq.mean_cosine < quality.mean_cosine,
          "noise lowers quality honestly");

    /* Deterministic seed sweep with a no-alignment identity control. */
    test_multiseed_alignment();

    if (failures) {
        printf("test_platonic: %d failures\n", failures);
        return 1;
    }
    printf("test_platonic: OK\n");
    return 0;
}
