#ifndef PLATONIC_H
#define PLATONIC_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Platonic representation alignment.
 *
 * Different embedding spaces (different models, modules, or sensors) may
 * encode the same underlying concepts in different coordinate frames.
 * Given anchor concepts present in both spaces, this module estimates the
 * orthogonal transform (rotation/reflection) between the frames by
 * orthogonal Procrustes analysis, reports how well that transform actually
 * fits, transplants keys from one space into the other, and probes for
 * "dark" concepts: present in the source, with no counterpart in the
 * target even after alignment.
 *
 * Everything fails closed: too few anchors, missing anchor keys, zero or
 * non-finite vectors, duplicate keys, a singular anchor configuration, or
 * a transform that does not converge to an orthogonal matrix are all
 * rejected with no state change. A low quality score is reported as-is;
 * nothing here promotes an alignment to "true" on its own.
 */

#define PLATONIC_MAX_DIM 64
#define PLATONIC_MAX_KEYS 256
#define PLATONIC_KEY_MAX 64

typedef enum {
    PLATONIC_OK = 0,
    PLATONIC_ERR_INVALID = -1,   /* NULL, bad dim, empty/oversize key */
    PLATONIC_ERR_NOT_FOUND = -2, /* key or anchor absent */
    PLATONIC_ERR_DUPLICATE = -3, /* key already present */
    PLATONIC_ERR_FULL = -4,      /* space at capacity */
    PLATONIC_ERR_ANCHORS = -5,   /* too few / degenerate anchors */
    PLATONIC_ERR_SINGULAR = -6,  /* no orthogonal transform determined */
    PLATONIC_ERR_QUALITY = -7    /* fit below caller's threshold */
} PlatonicStatus;

typedef struct {
    char key[PLATONIC_KEY_MAX];
    double vec[PLATONIC_MAX_DIM]; /* stored L2-normalized */
} PlatonicEntry;

typedef struct {
    size_t dim;
    size_t count;
    PlatonicEntry entries[PLATONIC_MAX_KEYS];
} PlatonicSpace;

/* Orthogonal transform mapping source-frame vectors into the target
 * frame: out[j] = sum_i in[i] * r[i][j]. */
typedef struct {
    size_t dim;
    double r[PLATONIC_MAX_DIM][PLATONIC_MAX_DIM];
} PlatonicAlignment;

typedef struct {
    size_t anchors;
    double mean_cosine;  /* mean cosine(aligned source anchor, target) */
    double min_cosine;   /* worst anchor; one bad anchor cannot hide */
    double rms_residual; /* RMS ||aligned - target|| over anchors */
} PlatonicQuality;

typedef struct {
    bool dark; /* true: no target counterpart at/above threshold */
    char nearest_key[PLATONIC_KEY_MAX]; /* empty when target is empty */
    double nearest_cosine;
} PlatonicProbe;

int platonic_space_init(PlatonicSpace* space, size_t dim);

/* Insert a key; the vector is validated (finite, non-zero) and stored
 * normalized. Duplicate keys are rejected, never silently replaced. */
int platonic_put(PlatonicSpace* space, const char* key, const double* vec);

/* Borrowed pointer to the stored normalized vector, or NULL. */
const double* platonic_get(const PlatonicSpace* space, const char* key);

int platonic_cosine(const double* a, const double* b, size_t dim,
                    double* out_cosine);

/*
 * Orthogonal Procrustes: find orthogonal R minimizing
 * sum_k ||src[anchor_k] R - dst[anchor_k]||^2, via the polar factor of
 * M = A^T B (Newton iteration X <- (X + X^-T)/2), verified orthogonal
 * before returning. Requires same dim in both spaces, at least `dim`
 * anchors, every anchor present in both, and a non-singular M.
 * On any failure *out is untouched.
 */
int platonic_align(const PlatonicSpace* src, const PlatonicSpace* dst,
                   const char* const* anchor_keys, size_t anchor_count,
                   PlatonicAlignment* out, PlatonicQuality* quality);

/* Apply an alignment to one vector (result re-normalized). */
int platonic_apply(const PlatonicAlignment* alignment, const double* vec,
                   double* out_vec);

/*
 * Transplant `key` from src into dst through the alignment. Fails closed
 * if the key is absent, already in dst, or (when min_mean_cosine > -1)
 * the supplied quality is below the caller's bar. Nothing is inserted on
 * failure.
 */
int platonic_transplant(const PlatonicSpace* src, PlatonicSpace* dst,
                        const PlatonicAlignment* alignment,
                        const PlatonicQuality* quality,
                        double min_mean_cosine, const char* key);

/*
 * Dark-memory probe: align src's `key` into dst's frame and find its
 * nearest neighbour there. If the best cosine is below `threshold`, the
 * concept is dark in dst: known to the source, unrepresented in the
 * target. The nearest neighbour is still reported for inspection.
 */
int platonic_probe_dark(const PlatonicSpace* src, const PlatonicSpace* dst,
                        const PlatonicAlignment* alignment, const char* key,
                        double threshold, PlatonicProbe* out);

#endif
