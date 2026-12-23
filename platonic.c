#include "platonic.h"

#include <math.h>
#include <string.h>

static bool key_valid(const char* key) {
    if (!key) return false;
    size_t n = strlen(key);
    return n > 0 && n < PLATONIC_KEY_MAX;
}

static bool vec_valid(const double* vec, size_t dim, double* norm_out) {
    if (!vec || dim == 0 || dim > PLATONIC_MAX_DIM) return false;
    double sq = 0.0;
    for (size_t i = 0; i < dim; i++) {
        if (!isfinite(vec[i])) return false;
        sq += vec[i] * vec[i];
    }
    double norm = sqrt(sq);
    if (!isfinite(norm) || norm < 1e-12) return false;
    if (norm_out) *norm_out = norm;
    return true;
}

int platonic_space_init(PlatonicSpace* space, size_t dim) {
    if (!space || dim == 0 || dim > PLATONIC_MAX_DIM)
        return PLATONIC_ERR_INVALID;
    memset(space, 0, sizeof(*space));
    space->dim = dim;
    return PLATONIC_OK;
}

const double* platonic_get(const PlatonicSpace* space, const char* key) {
    if (!space || !key_valid(key)) return NULL;
    for (size_t i = 0; i < space->count; i++)
        if (strcmp(space->entries[i].key, key) == 0)
            return space->entries[i].vec;
    return NULL;
}

int platonic_put(PlatonicSpace* space, const char* key, const double* vec) {
    if (!space || space->dim == 0 || !key_valid(key))
        return PLATONIC_ERR_INVALID;
    double norm = 0.0;
    if (!vec_valid(vec, space->dim, &norm)) return PLATONIC_ERR_INVALID;
    if (platonic_get(space, key)) return PLATONIC_ERR_DUPLICATE;
    if (space->count >= PLATONIC_MAX_KEYS) return PLATONIC_ERR_FULL;
    PlatonicEntry* e = &space->entries[space->count];
    memset(e, 0, sizeof(*e));
    memcpy(e->key, key, strlen(key) + 1);
    for (size_t i = 0; i < space->dim; i++) e->vec[i] = vec[i] / norm;
    space->count++;
    return PLATONIC_OK;
}

int platonic_cosine(const double* a, const double* b, size_t dim,
                    double* out_cosine) {
    double na = 0.0, nb = 0.0;
    if (!out_cosine || !vec_valid(a, dim, &na) || !vec_valid(b, dim, &nb))
        return PLATONIC_ERR_INVALID;
    double dot = 0.0;
    for (size_t i = 0; i < dim; i++) dot += a[i] * b[i];
    double c = dot / (na * nb);
    if (c > 1.0) c = 1.0;
    if (c < -1.0) c = -1.0;
    *out_cosine = c;
    return PLATONIC_OK;
}

/* Invert a dim x dim matrix (row-major stride PLATONIC_MAX_DIM) by
 * Gauss-Jordan with partial pivoting. False when singular. */
static bool mat_inverse(double m[][PLATONIC_MAX_DIM], size_t dim,
                        double inv[][PLATONIC_MAX_DIM]) {
    double aug[PLATONIC_MAX_DIM][2 * PLATONIC_MAX_DIM];
    for (size_t i = 0; i < dim; i++) {
        for (size_t j = 0; j < dim; j++) {
            aug[i][j] = m[i][j];
            aug[i][dim + j] = (i == j) ? 1.0 : 0.0;
        }
    }
    for (size_t col = 0; col < dim; col++) {
        size_t pivot = col;
        double best = fabs(aug[col][col]);
        for (size_t r = col + 1; r < dim; r++) {
            if (fabs(aug[r][col]) > best) {
                best = fabs(aug[r][col]);
                pivot = r;
            }
        }
        if (best < 1e-12) return false;
        if (pivot != col) {
            for (size_t j = 0; j < 2 * dim; j++) {
                double t = aug[col][j];
                aug[col][j] = aug[pivot][j];
                aug[pivot][j] = t;
            }
        }
        double d = aug[col][col];
        for (size_t j = 0; j < 2 * dim; j++) aug[col][j] /= d;
        for (size_t r = 0; r < dim; r++) {
            if (r == col) continue;
            double f = aug[r][col];
            if (f == 0.0) continue;
            for (size_t j = 0; j < 2 * dim; j++) aug[r][j] -= f * aug[col][j];
        }
    }
    for (size_t i = 0; i < dim; i++)
        for (size_t j = 0; j < dim; j++) inv[i][j] = aug[i][dim + j];
    return true;
}

int platonic_apply(const PlatonicAlignment* alignment, const double* vec,
                   double* out_vec) {
    if (!alignment || !out_vec) return PLATONIC_ERR_INVALID;
    double norm = 0.0;
    if (!vec_valid(vec, alignment->dim, &norm)) return PLATONIC_ERR_INVALID;
    double tmp[PLATONIC_MAX_DIM] = {0};
    for (size_t j = 0; j < alignment->dim; j++) {
        double s = 0.0;
        for (size_t i = 0; i < alignment->dim; i++)
            s += (vec[i] / norm) * alignment->r[i][j];
        tmp[j] = s;
    }
    double onorm = 0.0;
    if (!vec_valid(tmp, alignment->dim, &onorm)) return PLATONIC_ERR_SINGULAR;
    for (size_t j = 0; j < alignment->dim; j++) out_vec[j] = tmp[j] / onorm;
    return PLATONIC_OK;
}

int platonic_align(const PlatonicSpace* src, const PlatonicSpace* dst,
                   const char* const* anchor_keys, size_t anchor_count,
                   PlatonicAlignment* out, PlatonicQuality* quality) {
    if (!src || !dst || !anchor_keys || !out) return PLATONIC_ERR_INVALID;
    if (src->dim == 0 || src->dim != dst->dim) return PLATONIC_ERR_INVALID;
    size_t dim = src->dim;
    /* Fewer anchors than dimensions cannot determine an orthogonal
     * transform; refuse rather than invent the missing directions. */
    if (anchor_count < dim) return PLATONIC_ERR_ANCHORS;

    /* M = A^T B over anchor rows. */
    double m[PLATONIC_MAX_DIM][PLATONIC_MAX_DIM];
    memset(m, 0, sizeof(m));
    for (size_t k = 0; k < anchor_count; k++) {
        if (!key_valid(anchor_keys[k])) return PLATONIC_ERR_INVALID;
        for (size_t p = 0; p < k; p++)
            if (strcmp(anchor_keys[p], anchor_keys[k]) == 0)
                return PLATONIC_ERR_ANCHORS; /* duplicate anchor */
        const double* a = platonic_get(src, anchor_keys[k]);
        const double* b = platonic_get(dst, anchor_keys[k]);
        if (!a || !b) return PLATONIC_ERR_NOT_FOUND;
        for (size_t i = 0; i < dim; i++)
            for (size_t j = 0; j < dim; j++) m[i][j] += a[i] * b[j];
    }

    /* Polar factor of M by Newton iteration: X <- (X + X^-T) / 2.
     * Converges to the orthogonal Procrustes solution for non-singular M. */
    double x[PLATONIC_MAX_DIM][PLATONIC_MAX_DIM];
    double inv[PLATONIC_MAX_DIM][PLATONIC_MAX_DIM];
    memcpy(x, m, sizeof(x));
    bool converged = false;
    for (int iter = 0; iter < 100; iter++) {
        if (!mat_inverse(x, dim, inv)) return PLATONIC_ERR_SINGULAR;
        double max_delta = 0.0;
        for (size_t i = 0; i < dim; i++) {
            for (size_t j = 0; j < dim; j++) {
                double next = 0.5 * (x[i][j] + inv[j][i]);
                double delta = fabs(next - x[i][j]);
                if (delta > max_delta) max_delta = delta;
                x[i][j] = next;
            }
        }
        if (max_delta < 1e-13) {
            converged = true;
            break;
        }
    }
    if (!converged) return PLATONIC_ERR_SINGULAR;

    /* Verify orthogonality before trusting the transform. */
    for (size_t i = 0; i < dim; i++) {
        for (size_t j = 0; j < dim; j++) {
            double s = 0.0;
            for (size_t k = 0; k < dim; k++) s += x[k][i] * x[k][j];
            double want = (i == j) ? 1.0 : 0.0;
            if (fabs(s - want) > 1e-9) return PLATONIC_ERR_SINGULAR;
        }
    }

    PlatonicAlignment result;
    memset(&result, 0, sizeof(result));
    result.dim = dim;
    memcpy(result.r, x, sizeof(result.r));

    if (quality) {
        double sum_cos = 0.0, min_cos = 1.0, sum_sq = 0.0;
        for (size_t k = 0; k < anchor_count; k++) {
            const double* a = platonic_get(src, anchor_keys[k]);
            const double* b = platonic_get(dst, anchor_keys[k]);
            double aligned[PLATONIC_MAX_DIM];
            int rc = platonic_apply(&result, a, aligned);
            if (rc != PLATONIC_OK) return rc;
            double c = 0.0;
            rc = platonic_cosine(aligned, b, dim, &c);
            if (rc != PLATONIC_OK) return rc;
            sum_cos += c;
            if (c < min_cos) min_cos = c;
            for (size_t i = 0; i < dim; i++) {
                double d = aligned[i] - b[i];
                sum_sq += d * d;
            }
        }
        quality->anchors = anchor_count;
        quality->mean_cosine = sum_cos / (double)anchor_count;
        quality->min_cosine = min_cos;
        quality->rms_residual = sqrt(sum_sq / (double)anchor_count);
    }

    *out = result;
    return PLATONIC_OK;
}

int platonic_transplant(const PlatonicSpace* src, PlatonicSpace* dst,
                        const PlatonicAlignment* alignment,
                        const PlatonicQuality* quality,
                        double min_mean_cosine, const char* key) {
    if (!src || !dst || !alignment || !key_valid(key))
        return PLATONIC_ERR_INVALID;
    if (src->dim != dst->dim || alignment->dim != src->dim)
        return PLATONIC_ERR_INVALID;
    if (min_mean_cosine > -1.0) {
        if (!quality || !isfinite(quality->mean_cosine) ||
            quality->mean_cosine < min_mean_cosine)
            return PLATONIC_ERR_QUALITY;
    }
    const double* vec = platonic_get(src, key);
    if (!vec) return PLATONIC_ERR_NOT_FOUND;
    if (platonic_get(dst, key)) return PLATONIC_ERR_DUPLICATE;
    double aligned[PLATONIC_MAX_DIM];
    int rc = platonic_apply(alignment, vec, aligned);
    if (rc != PLATONIC_OK) return rc;
    return platonic_put(dst, key, aligned);
}

int platonic_probe_dark(const PlatonicSpace* src, const PlatonicSpace* dst,
                        const PlatonicAlignment* alignment, const char* key,
                        double threshold, PlatonicProbe* out) {
    if (!src || !dst || !alignment || !out || !key_valid(key) ||
        !isfinite(threshold))
        return PLATONIC_ERR_INVALID;
    if (src->dim != dst->dim || alignment->dim != src->dim)
        return PLATONIC_ERR_INVALID;
    const double* vec = platonic_get(src, key);
    if (!vec) return PLATONIC_ERR_NOT_FOUND;
    double aligned[PLATONIC_MAX_DIM];
    int rc = platonic_apply(alignment, vec, aligned);
    if (rc != PLATONIC_OK) return rc;

    memset(out, 0, sizeof(*out));
    out->dark = true;
    out->nearest_cosine = -1.0;
    for (size_t i = 0; i < dst->count; i++) {
        double c = 0.0;
        rc = platonic_cosine(aligned, dst->entries[i].vec, dst->dim, &c);
        if (rc != PLATONIC_OK) return rc;
        if (c > out->nearest_cosine) {
            out->nearest_cosine = c;
            memcpy(out->nearest_key, dst->entries[i].key,
                   strlen(dst->entries[i].key) + 1);
        }
    }
    out->dark = !(dst->count > 0 && out->nearest_cosine >= threshold);
    return PLATONIC_OK;
}
