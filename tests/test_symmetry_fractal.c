#include "symmetry_fractal.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                    \
        }                                                                  \
    } while (0)

static bool close_to(double a, double b, double tol)
{
    return fabs(a - b) <= tol;
}

int main(void)
{
    /* Permutation group laws. */
    size_t p[] = {1, 2, 0, 4, 3}; /* 3-cycle x transposition: order 6 */
    size_t q[] = {4, 3, 2, 1, 0};
    size_t bad[] = {0, 0, 2, 3, 4};
    size_t out[5];
    size_t inv[5];
    size_t order = 0;
    CHECK(symf_perm_is_bijection(p, 5));
    CHECK(!symf_perm_is_bijection(bad, 5));
    CHECK(!symf_perm_is_bijection(p, 0));
    CHECK(!symf_perm_is_bijection(NULL, 5));
    CHECK(symf_perm_inverse(p, 5, inv) == SYMF_OK);
    CHECK(symf_perm_compose(p, inv, 5, out) == SYMF_OK);
    for (size_t i = 0; i < 5; i++) CHECK(out[i] == i);
    CHECK(symf_perm_compose(inv, p, 5, out) == SYMF_OK);
    for (size_t i = 0; i < 5; i++) CHECK(out[i] == i);
    /* Associativity spot check. */
    size_t pq[5], pqr1[5], qr[5], pqr2[5];
    CHECK(symf_perm_compose(p, q, 5, pq) == SYMF_OK);
    CHECK(symf_perm_compose(pq, inv, 5, pqr1) == SYMF_OK);
    CHECK(symf_perm_compose(q, inv, 5, qr) == SYMF_OK);
    CHECK(symf_perm_compose(p, qr, 5, pqr2) == SYMF_OK);
    CHECK(memcmp(pqr1, pqr2, sizeof(pqr1)) == 0);
    CHECK(symf_perm_order(p, 5, 1000, &order) == SYMF_OK && order == 6);
    CHECK(symf_perm_order(p, 5, 5, &order) == SYMF_ERR_OVERFLOW);
    /* p^6 = identity, p^3 != identity (order is exactly 6). */
    size_t acc[5] = {0, 1, 2, 3, 4};
    for (int k = 0; k < 6; k++) {
        size_t nxt[5];
        CHECK(symf_perm_compose(p, acc, 5, nxt) == SYMF_OK);
        memcpy(acc, nxt, sizeof(acc));
        if (k == 2) {
            bool ident = true;
            for (size_t i = 0; i < 5; i++) ident = ident && acc[i] == i;
            CHECK(!ident);
        }
    }
    for (size_t i = 0; i < 5; i++) CHECK(acc[i] == i);
    /* Rejected compose leaves out untouched. */
    size_t sentinel[5] = {9, 9, 9, 9, 9};
    memcpy(out, sentinel, sizeof(out));
    CHECK(symf_perm_compose(bad, p, 5, out) == SYMF_ERR_NOT_BIJECTIVE);
    CHECK(memcmp(out, sentinel, sizeof(out)) == 0);

    /* Invariance residual: invariant vector 0, broken vector exact. */
    double vinv[] = {7, 7, 7, 3, 3};
    double vbad[] = {7, 7, 8, 3, 3};
    double res = -1;
    CHECK(symf_perm_invariance_residual(p, 5, vinv, &res) == SYMF_OK);
    CHECK(res == 0.0);
    CHECK(symf_perm_invariance_residual(p, 5, vbad, &res) == SYMF_OK);
    CHECK(close_to(res, 1.0, 1e-12));
    double applied[5];
    CHECK(symf_perm_apply(p, 5, vbad, applied) == SYMF_OK);
    CHECK(applied[0] == 7 && applied[1] == 8 && applied[2] == 7);
    double vnan[] = {1, NAN, 3, 4, 5};
    CHECK(symf_perm_apply(p, 5, vnan, applied) == SYMF_ERR_INVALID);

    /* Orthogonal check: rotation passes, shear fails. */
    double rot90[] = {0, -1, 1, 0};
    double shear[] = {1, 1, 0, 1};
    double dev = -1;
    CHECK(symf_orthogonal_check(rot90, 2, 1e-12, &dev) == SYMF_OK);
    CHECK(dev <= 1e-12);
    CHECK(symf_orthogonal_check(shear, 2, 1e-12, &dev) ==
          SYMF_ERR_NOT_ORTHOGONAL);
    CHECK(dev > 0.5);

    /* Point-set invariance: square under 90-degree rotation is exact;
     * one moved corner breaks it measurably; shear rejected outright. */
    double square[] = {1, 1, -1, 1, -1, -1, 1, -1};
    SymfInvariance invr;
    CHECK(symf_pointset_invariance(square, 4, 2, rot90, 1e-12, &invr) ==
          SYMF_OK);
    CHECK(invr.mean_nearest == 0.0 && invr.max_nearest == 0.0);
    double broken[] = {1, 1, -1, 1, -1, -1, 1.5, -1};
    CHECK(symf_pointset_invariance(broken, 4, 2, rot90, 1e-12, &invr) ==
          SYMF_OK);
    CHECK(invr.max_nearest > 0.4 && invr.mean_nearest > 0.0);
    CHECK(symf_pointset_invariance(square, 4, 2, shear, 1e-12, &invr) ==
          SYMF_ERR_NOT_ORTHOGONAL);
    /* Reflection symmetry of a rectangle across the x-axis. */
    double reflect_x[] = {1, 0, 0, -1};
    double rect[] = {2, 1, -2, 1, -2, -1, 2, -1};
    CHECK(symf_pointset_invariance(rect, 4, 2, reflect_x, 1e-12, &invr) ==
          SYMF_OK);
    CHECK(invr.max_nearest == 0.0);

    /* Pairing residual: same multiset 0; shifted spectrum exact. */
    double spec_a[] = {1, 4, 9, 16};
    double spec_b[] = {16, 1, 9, 4};
    double spec_c[] = {2, 5, 10, 17};
    double mean = -1, mx = -1;
    CHECK(symf_pairing_residual(spec_a, spec_b, 4, &mean, &mx) == SYMF_OK);
    CHECK(mean == 0.0 && mx == 0.0);
    CHECK(symf_pairing_residual(spec_a, spec_c, 4, &mean, &mx) == SYMF_OK);
    CHECK(close_to(mean, 1.0, 1e-12) && close_to(mx, 1.0, 1e-12));

    /* Box counting: Sierpinski triangle counts 3^k at eps 2^-k give
     * dimension log(3)/log(2) ~ 1.585 with perfect fit; a line gives 1;
     * a filled square gives 2. */
    double eps[6];
    size_t sierp[6], line[6], filled[6];
    size_t c3 = 1, c2 = 1, c4 = 1;
    for (int k = 0; k < 6; k++) {
        eps[k] = pow(0.5, k);
        sierp[k] = c3;
        line[k] = c2;
        filled[k] = c4;
        c3 *= 3;
        c2 *= 2;
        c4 *= 4;
    }
    SymfDimension dim;
    CHECK(symf_box_counting_dimension(eps, sierp, 6, &dim) == SYMF_OK);
    CHECK(close_to(dim.dimension, log(3.0) / log(2.0), 1e-9));
    CHECK(close_to(dim.r_squared, 1.0, 1e-9));
    CHECK(symf_box_counting_dimension(eps, line, 6, &dim) == SYMF_OK);
    CHECK(close_to(dim.dimension, 1.0, 1e-9));
    CHECK(symf_box_counting_dimension(eps, filled, 6, &dim) == SYMF_OK);
    CHECK(close_to(dim.dimension, 2.0, 1e-9));
    /* Inconsistent data rejected: count drops at finer scale. */
    size_t dropping[] = {1, 4, 3, 9};
    double eps4[] = {1, 0.5, 0.25, 0.125};
    CHECK(symf_box_counting_dimension(eps4, dropping, 4, &dim) ==
          SYMF_ERR_DEGENERATE);
    CHECK(symf_box_counting_dimension(eps4, sierp, 2, &dim) ==
          SYMF_ERR_INVALID);

    /* IFS: Sierpinski maps are contractions; points stay in the unit
     * triangle's bounding square; deterministic per seed; expanding
     * map rejected before writing. */
    SymfAffine2 tri[3] = {
        {0.5, 0, 0, 0.5, 0, 0},
        {0.5, 0, 0, 0.5, 0.5, 0},
        {0.5, 0, 0, 0.5, 0.25, 0.5},
    };
    double bound = 0;
    CHECK(symf_affine_contraction_bound(&tri[0], &bound) == SYMF_OK);
    CHECK(close_to(bound, sqrt(0.5), 1e-12));
    static double pts[2 * 512];
    static double pts2[2 * 512];
    CHECK(symf_ifs_iterate(tri, 3, 0.0, 0.0, 20, 512, 42, pts) == SYMF_OK);
    for (int i = 0; i < 512; i++) {
        CHECK(pts[2 * i] >= 0.0 && pts[2 * i] <= 1.0);
        CHECK(pts[2 * i + 1] >= 0.0 && pts[2 * i + 1] <= 1.0);
    }
    CHECK(symf_ifs_iterate(tri, 3, 0.0, 0.0, 20, 512, 42, pts2) == SYMF_OK);
    CHECK(memcmp(pts, pts2, sizeof(pts)) == 0);
    CHECK(symf_ifs_iterate(tri, 3, 0.0, 0.0, 20, 512, 43, pts2) == SYMF_OK);
    CHECK(memcmp(pts, pts2, sizeof(pts)) != 0);
    SymfAffine2 expanding[1] = {{1.5, 0, 0, 1.5, 0, 0}};
    double guard[4] = {-99, -99, -99, -99};
    CHECK(symf_ifs_iterate(expanding, 1, 0, 0, 0, 2, 1, guard) ==
          SYMF_ERR_NOT_CONTRACTIVE);
    CHECK(guard[0] == -99 && guard[3] == -99);
    /* Self-similarity sanity: IFS points' box counts at two scales
     * grow faster than a line, slower than a filled square. */
    {
        size_t occ_coarse = 0, occ_fine = 0;
        bool coarse[4][4] = {{false}};
        bool fine[16][16] = {{false}};
        for (int i = 0; i < 512; i++) {
            int cx = (int)(pts[2 * i] * 4);
            int cy = (int)(pts[2 * i + 1] * 4);
            int fx = (int)(pts[2 * i] * 16);
            int fy = (int)(pts[2 * i + 1] * 16);
            if (cx > 3) cx = 3;
            if (cy > 3) cy = 3;
            if (fx > 15) fx = 15;
            if (fy > 15) fy = 15;
            coarse[cy][cx] = true;
            fine[fy][fx] = true;
        }
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 4; j++) occ_coarse += coarse[i][j] ? 1 : 0;
        for (int i = 0; i < 16; i++)
            for (int j = 0; j < 16; j++) occ_fine += fine[i][j] ? 1 : 0;
        CHECK(occ_fine > occ_coarse);
        CHECK(occ_fine < 16 * 16); /* not area-filling */
    }

    if (failures) {
        fprintf(stderr, "test_symmetry_fractal: %d failures\n", failures);
        return 1;
    }
    printf("test_symmetry_fractal: OK\n");
    return 0;
}
