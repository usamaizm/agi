#ifndef SYMMETRY_FRACTAL_H
#define SYMMETRY_FRACTAL_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Symmetry and fractal structure metrics (lane BD).
 *
 * Usama's evolution direction for AGI is toward symmetry, supersymmetry
 * and fractals. This module makes the first two of those words measurable
 * in the only honest way available today: as exact, testable structure
 * over finite data.
 *
 * Symmetry:
 *  - Permutations as a group action: validation (bijection), composition,
 *    inverse, application to a vector, cycle order. A permutation that is
 *    not a bijection is rejected, never repaired.
 *  - Orthogonal transforms (rotations/reflections) checked for actual
 *    orthogonality, and an invariance score for a point set: how far the
 *    transformed set lands from the original set, point to nearest point.
 *    A perfect symmetry scores exactly 0; a broken one scores what it
 *    scores. Nothing here declares a symmetry "present" -- the caller
 *    supplies the bar, the module supplies the number.
 *  - Partner pairing: how well two finite spectra pair up elementwise
 *    after sorting (a toy, graded-pairing residual). This is a pairing
 *    metric only; it is NOT supersymmetry and makes no physics claim.
 *
 * Fractals:
 *  - Box-counting dimension estimated from occupied-cell counts at
 *    several scales by least-squares slope in log-log space, with the
 *    fit quality (R^2) reported beside it. A dimension without its fit
 *    quality would be a claim without evidence, so both are returned.
 *  - Iterated function systems: affine maps in 2D admitted only when
 *    they are contractions (operator norm bound < 1), iterated with a
 *    deterministic seeded choice sequence (chaos game) into a bounded
 *    point buffer. Non-contractive maps are rejected fail-closed:
 *    without contraction there is no attractor, only divergence.
 *
 * Everything fails closed: NULL, non-finite, empty, oversize, duplicate,
 * or degenerate inputs are rejected with outputs untouched.
 * Infrastructure beside platonic/node_bus; not a registered module and
 * no production caller yet.
 */

#define SYMF_MAX_PERM 256
#define SYMF_MAX_DIM 16
#define SYMF_MAX_POINTS 4096
#define SYMF_MAX_SCALES 32
#define SYMF_MAX_IFS_MAPS 16

typedef enum {
    SYMF_OK = 0,
    SYMF_ERR_INVALID = -1,    /* NULL, empty, oversize, non-finite */
    SYMF_ERR_NOT_BIJECTIVE = -2,
    SYMF_ERR_NOT_ORTHOGONAL = -3,
    SYMF_ERR_NOT_CONTRACTIVE = -4,
    SYMF_ERR_DEGENERATE = -5, /* scales/counts cannot determine a slope */
    SYMF_ERR_OVERFLOW = -6    /* group order exceeds the bound */
} SymfStatus;

/* ---- Permutation group action ---- */

/* True iff perm[0..n) is a bijection on {0..n). n must be 1..MAX. */
bool symf_perm_is_bijection(const size_t* perm, size_t n);

/* out = a after b: out[i] = a[b[i]]. Both must be bijections. */
int symf_perm_compose(const size_t* a, const size_t* b, size_t n,
                      size_t* out);

/* out[perm[i]] = i. perm must be a bijection. */
int symf_perm_inverse(const size_t* perm, size_t n, size_t* out);

/* out[i] = in[perm[i]] (relabeling action on coordinates). */
int symf_perm_apply(const size_t* perm, size_t n, const double* in,
                    double* out);

/*
 * Group order of a single permutation: lcm of its cycle lengths.
 * Fails with SYMF_ERR_OVERFLOW if the order exceeds `bound` rather than
 * wrapping or approximating.
 */
int symf_perm_order(const size_t* perm, size_t n, size_t bound,
                    size_t* out_order);

/*
 * Permutation invariance residual of a vector: max |in[i] - in[perm[i]]|.
 * Exactly 0 iff the vector is invariant under the relabeling.
 */
int symf_perm_invariance_residual(const size_t* perm, size_t n,
                                  const double* in, double* out_residual);

/* ---- Orthogonal transforms and point-set invariance ---- */

/*
 * Check row-major dim x dim matrix r for orthogonality within tol:
 * max |r r^T - I| <= tol. tol must be finite and >= 0.
 */
int symf_orthogonal_check(const double* r, size_t dim, double tol,
                          double* out_max_deviation);

/* out = r * in (row-major). No orthogonality assumed or checked here. */
int symf_transform_apply(const double* r, size_t dim, const double* in,
                         double* out);

typedef struct {
    double mean_nearest; /* mean distance transformed point -> nearest original */
    double max_nearest;  /* worst point; one outlier cannot hide */
    size_t points;
} SymfInvariance;

/*
 * Invariance score of a point set under an orthogonal transform.
 * points is count x dim row-major. r must pass orthogonality at tol.
 * Perfect symmetry of the set scores mean = max = 0.
 */
int symf_pointset_invariance(const double* points, size_t count, size_t dim,
                             const double* r, double tol,
                             SymfInvariance* out);

/*
 * Partner-pairing residual between two spectra of equal length:
 * sort copies of both, report mean/max |a_sorted[i] - b_sorted[i]|.
 * Equal multisets score exactly 0. Toy pairing metric only.
 */
int symf_pairing_residual(const double* a, const double* b, size_t n,
                          double* out_mean, double* out_max);

/* ---- Fractals ---- */

typedef struct {
    double dimension; /* box-counting slope estimate */
    double r_squared; /* fit quality in [0,1]; reported, never hidden */
    size_t scales;
} SymfDimension;

/*
 * Box-counting dimension from occupied counts: counts[k] cells of side
 * eps[k] occupied. Requires >= 3 scales, eps strictly decreasing and
 * positive, counts positive and non-decreasing as eps shrinks (a count
 * that drops at finer scale is inconsistent data, rejected).
 * Dimension = slope of log(count) vs log(1/eps), least squares.
 */
int symf_box_counting_dimension(const double* eps, const size_t* counts,
                                size_t scales, SymfDimension* out);

/* One affine map in 2D: [x'] = [a b][x] + [e]; [y'] = [c d][y] + [f]. */
typedef struct {
    double a, b, c, d, e, f;
} SymfAffine2;

/*
 * Contraction bound: largest singular value bound via Frobenius norm
 * (an upper bound, so admission is conservative). Returns the bound;
 * a map is admissible for an IFS only when bound < 1.
 */
int symf_affine_contraction_bound(const SymfAffine2* map, double* out_bound);

/*
 * Chaos-game iteration of an IFS. Every map must be contractive
 * (bound < 1) or the whole call is rejected before any point is
 * written. Choice sequence is a deterministic LCG from `seed`
 * (seed 0 is remapped, never a stuck sequence). Writes exactly
 * `iterations` points (x,y interleaved) into out_xy, which must hold
 * 2*iterations doubles; iterations 1..SYMF_MAX_POINTS. The first
 * `burn_in` iterates are discarded (must be < iterations + burn_in
 * budget: burn_in <= SYMF_MAX_POINTS). Same seed => same points.
 */
int symf_ifs_iterate(const SymfAffine2* maps, size_t map_count,
                     double start_x, double start_y, size_t burn_in,
                     size_t iterations, unsigned long long seed,
                     double* out_xy);

#endif
