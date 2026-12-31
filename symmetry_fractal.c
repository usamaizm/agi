#include "symmetry_fractal.h"

#include <math.h>
#include <string.h>

static bool finite_vec(const double* v, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        if (!isfinite(v[i])) return false;
    }
    return true;
}

bool symf_perm_is_bijection(const size_t* perm, size_t n)
{
    if (!perm || n == 0 || n > SYMF_MAX_PERM) return false;
    bool seen[SYMF_MAX_PERM] = {false};
    for (size_t i = 0; i < n; i++) {
        if (perm[i] >= n || seen[perm[i]]) return false;
        seen[perm[i]] = true;
    }
    return true;
}

int symf_perm_compose(const size_t* a, const size_t* b, size_t n, size_t* out)
{
    if (!out || !symf_perm_is_bijection(a, n) ||
        !symf_perm_is_bijection(b, n)) {
        return SYMF_ERR_NOT_BIJECTIVE;
    }
    size_t tmp[SYMF_MAX_PERM];
    for (size_t i = 0; i < n; i++) tmp[i] = a[b[i]];
    memcpy(out, tmp, n * sizeof(size_t));
    return SYMF_OK;
}

int symf_perm_inverse(const size_t* perm, size_t n, size_t* out)
{
    if (!out || !symf_perm_is_bijection(perm, n)) {
        return SYMF_ERR_NOT_BIJECTIVE;
    }
    size_t tmp[SYMF_MAX_PERM];
    for (size_t i = 0; i < n; i++) tmp[perm[i]] = i;
    memcpy(out, tmp, n * sizeof(size_t));
    return SYMF_OK;
}

int symf_perm_apply(const size_t* perm, size_t n, const double* in,
                    double* out)
{
    if (!in || !out || !symf_perm_is_bijection(perm, n)) {
        return SYMF_ERR_NOT_BIJECTIVE;
    }
    if (!finite_vec(in, n)) return SYMF_ERR_INVALID;
    double tmp[SYMF_MAX_PERM];
    for (size_t i = 0; i < n; i++) tmp[i] = in[perm[i]];
    memcpy(out, tmp, n * sizeof(double));
    return SYMF_OK;
}

static size_t gcd_sz(size_t a, size_t b)
{
    while (b) {
        size_t t = a % b;
        a = b;
        b = t;
    }
    return a;
}

int symf_perm_order(const size_t* perm, size_t n, size_t bound,
                    size_t* out_order)
{
    if (!out_order || bound == 0 || !symf_perm_is_bijection(perm, n)) {
        return SYMF_ERR_NOT_BIJECTIVE;
    }
    bool seen[SYMF_MAX_PERM] = {false};
    size_t order = 1;
    for (size_t i = 0; i < n; i++) {
        if (seen[i]) continue;
        size_t len = 0;
        size_t j = i;
        while (!seen[j]) {
            seen[j] = true;
            j = perm[j];
            len++;
        }
        size_t g = gcd_sz(order, len);
        size_t reduced = order / g;
        if (reduced > bound / len) return SYMF_ERR_OVERFLOW;
        order = reduced * len;
    }
    *out_order = order;
    return SYMF_OK;
}

int symf_perm_invariance_residual(const size_t* perm, size_t n,
                                  const double* in, double* out_residual)
{
    if (!in || !out_residual || !symf_perm_is_bijection(perm, n)) {
        return SYMF_ERR_NOT_BIJECTIVE;
    }
    if (!finite_vec(in, n)) return SYMF_ERR_INVALID;
    double worst = 0.0;
    for (size_t i = 0; i < n; i++) {
        double d = fabs(in[i] - in[perm[i]]);
        if (d > worst) worst = d;
    }
    *out_residual = worst;
    return SYMF_OK;
}

int symf_orthogonal_check(const double* r, size_t dim, double tol,
                          double* out_max_deviation)
{
    if (!r || !out_max_deviation || dim == 0 || dim > SYMF_MAX_DIM ||
        !isfinite(tol) || tol < 0.0 || !finite_vec(r, dim * dim)) {
        return SYMF_ERR_INVALID;
    }
    double worst = 0.0;
    for (size_t i = 0; i < dim; i++) {
        for (size_t j = 0; j < dim; j++) {
            double dot = 0.0;
            for (size_t k = 0; k < dim; k++) {
                dot += r[i * dim + k] * r[j * dim + k];
            }
            double want = (i == j) ? 1.0 : 0.0;
            double d = fabs(dot - want);
            if (d > worst) worst = d;
        }
    }
    *out_max_deviation = worst;
    return worst <= tol ? SYMF_OK : SYMF_ERR_NOT_ORTHOGONAL;
}

int symf_transform_apply(const double* r, size_t dim, const double* in,
                         double* out)
{
    if (!r || !in || !out || dim == 0 || dim > SYMF_MAX_DIM ||
        !finite_vec(r, dim * dim) || !finite_vec(in, dim)) {
        return SYMF_ERR_INVALID;
    }
    double tmp[SYMF_MAX_DIM];
    for (size_t i = 0; i < dim; i++) {
        double s = 0.0;
        for (size_t k = 0; k < dim; k++) s += r[i * dim + k] * in[k];
        tmp[i] = s;
    }
    memcpy(out, tmp, dim * sizeof(double));
    return SYMF_OK;
}

int symf_pointset_invariance(const double* points, size_t count, size_t dim,
                             const double* r, double tol,
                             SymfInvariance* out)
{
    if (!points || !r || !out || count == 0 || count > SYMF_MAX_POINTS ||
        dim == 0 || dim > SYMF_MAX_DIM ||
        !finite_vec(points, count * dim)) {
        return SYMF_ERR_INVALID;
    }
    double dev = 0.0;
    int rc = symf_orthogonal_check(r, dim, tol, &dev);
    if (rc != SYMF_OK) return rc;
    double sum = 0.0;
    double worst = 0.0;
    for (size_t i = 0; i < count; i++) {
        double tp[SYMF_MAX_DIM];
        rc = symf_transform_apply(r, dim, points + i * dim, tp);
        if (rc != SYMF_OK) return rc;
        double best = -1.0;
        for (size_t j = 0; j < count; j++) {
            double sq = 0.0;
            for (size_t k = 0; k < dim; k++) {
                double d = tp[k] - points[j * dim + k];
                sq += d * d;
            }
            double dist = sqrt(sq);
            if (best < 0.0 || dist < best) best = dist;
        }
        sum += best;
        if (best > worst) worst = best;
    }
    out->mean_nearest = sum / (double)count;
    out->max_nearest = worst;
    out->points = count;
    return SYMF_OK;
}

static void sort_doubles(double* v, size_t n)
{
    for (size_t i = 1; i < n; i++) {
        double key = v[i];
        size_t j = i;
        while (j > 0 && v[j - 1] > key) {
            v[j] = v[j - 1];
            j--;
        }
        v[j] = key;
    }
}

int symf_pairing_residual(const double* a, const double* b, size_t n,
                          double* out_mean, double* out_max)
{
    if (!a || !b || !out_mean || !out_max || n == 0 ||
        n > SYMF_MAX_POINTS || !finite_vec(a, n) || !finite_vec(b, n)) {
        return SYMF_ERR_INVALID;
    }
    double sa[SYMF_MAX_POINTS];
    double sb[SYMF_MAX_POINTS];
    memcpy(sa, a, n * sizeof(double));
    memcpy(sb, b, n * sizeof(double));
    sort_doubles(sa, n);
    sort_doubles(sb, n);
    double sum = 0.0;
    double worst = 0.0;
    for (size_t i = 0; i < n; i++) {
        double d = fabs(sa[i] - sb[i]);
        sum += d;
        if (d > worst) worst = d;
    }
    *out_mean = sum / (double)n;
    *out_max = worst;
    return SYMF_OK;
}

int symf_box_counting_dimension(const double* eps, const size_t* counts,
                                size_t scales, SymfDimension* out)
{
    if (!eps || !counts || !out || scales < 3 || scales > SYMF_MAX_SCALES) {
        return SYMF_ERR_INVALID;
    }
    for (size_t i = 0; i < scales; i++) {
        if (!isfinite(eps[i]) || eps[i] <= 0.0 || counts[i] == 0) {
            return SYMF_ERR_INVALID;
        }
        if (i > 0) {
            if (!(eps[i] < eps[i - 1])) return SYMF_ERR_DEGENERATE;
            if (counts[i] < counts[i - 1]) return SYMF_ERR_DEGENERATE;
        }
    }
    double xs[SYMF_MAX_SCALES];
    double ys[SYMF_MAX_SCALES];
    double mx = 0.0, my = 0.0;
    for (size_t i = 0; i < scales; i++) {
        xs[i] = log(1.0 / eps[i]);
        ys[i] = log((double)counts[i]);
        mx += xs[i];
        my += ys[i];
    }
    mx /= (double)scales;
    my /= (double)scales;
    double sxx = 0.0, sxy = 0.0, syy = 0.0;
    for (size_t i = 0; i < scales; i++) {
        double dx = xs[i] - mx;
        double dy = ys[i] - my;
        sxx += dx * dx;
        sxy += dx * dy;
        syy += dy * dy;
    }
    if (sxx <= 0.0) return SYMF_ERR_DEGENERATE;
    double slope = sxy / sxx;
    double r2 = 1.0;
    if (syy > 0.0) {
        r2 = (sxy * sxy) / (sxx * syy);
        if (r2 > 1.0) r2 = 1.0;
        if (r2 < 0.0) r2 = 0.0;
    }
    if (!isfinite(slope) || slope < 0.0) return SYMF_ERR_DEGENERATE;
    out->dimension = slope;
    out->r_squared = r2;
    out->scales = scales;
    return SYMF_OK;
}

int symf_affine_contraction_bound(const SymfAffine2* map, double* out_bound)
{
    if (!map || !out_bound || !isfinite(map->a) || !isfinite(map->b) ||
        !isfinite(map->c) || !isfinite(map->d) || !isfinite(map->e) ||
        !isfinite(map->f)) {
        return SYMF_ERR_INVALID;
    }
    double fro = sqrt(map->a * map->a + map->b * map->b + map->c * map->c +
                      map->d * map->d);
    if (!isfinite(fro)) return SYMF_ERR_INVALID;
    *out_bound = fro;
    return SYMF_OK;
}

int symf_ifs_iterate(const SymfAffine2* maps, size_t map_count,
                     double start_x, double start_y, size_t burn_in,
                     size_t iterations, unsigned long long seed,
                     double* out_xy)
{
    if (!maps || !out_xy || map_count == 0 ||
        map_count > SYMF_MAX_IFS_MAPS || iterations == 0 ||
        iterations > SYMF_MAX_POINTS || burn_in > SYMF_MAX_POINTS ||
        !isfinite(start_x) || !isfinite(start_y)) {
        return SYMF_ERR_INVALID;
    }
    for (size_t i = 0; i < map_count; i++) {
        double bound = 0.0;
        int rc = symf_affine_contraction_bound(&maps[i], &bound);
        if (rc != SYMF_OK) return rc;
        if (!(bound < 1.0)) return SYMF_ERR_NOT_CONTRACTIVE;
    }
    unsigned long long state = seed ? seed : 0x9E3779B97F4A7C15ULL;
    double x = start_x;
    double y = start_y;
    size_t total = burn_in + iterations;
    size_t written = 0;
    for (size_t step = 0; step < total; step++) {
        /* xorshift64*: deterministic across platforms. */
        state ^= state >> 12;
        state ^= state << 25;
        state ^= state >> 27;
        unsigned long long r = state * 0x2545F4914F6CDD1DULL;
        const SymfAffine2* m = &maps[(size_t)(r % map_count)];
        double nx = m->a * x + m->b * y + m->e;
        double ny = m->c * x + m->d * y + m->f;
        x = nx;
        y = ny;
        if (!isfinite(x) || !isfinite(y)) return SYMF_ERR_INVALID;
        if (step >= burn_in) {
            out_xy[2 * written] = x;
            out_xy[2 * written + 1] = y;
            written++;
        }
    }
    return SYMF_OK;
}
