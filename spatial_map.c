#include "spatial_map.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static bool cell_in_range(SpatialCell c) {
    return c.x >= SPATIAL_CELL_MIN && c.x <= SPATIAL_CELL_MAX &&
           c.y >= SPATIAL_CELL_MIN && c.y <= SPATIAL_CELL_MAX &&
           c.z >= SPATIAL_CELL_MIN && c.z <= SPATIAL_CELL_MAX;
}

static bool finite3(const double v[3]) {
    return v && isfinite(v[0]) && isfinite(v[1]) && isfinite(v[2]);
}

static double dot3(const double a[3], const double b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static int normalize3(const double in[3], double out[3]) {
    if (!finite3(in) || !out) return SPATIAL_ERR_INVALID;
    double n = sqrt(dot3(in, in));
    if (!(n > 0.0) || !isfinite(n)) return SPATIAL_ERR_INVALID;
    out[0] = in[0] / n;
    out[1] = in[1] / n;
    out[2] = in[2] / n;
    return SPATIAL_OK;
}

/* ---- Morton ---- */

static uint64_t dilate21(uint32_t v) {
    uint64_t x = v & 0x1fffffULL;
    x = (x | (x << 32)) & 0x1f00000000ffffULL;
    x = (x | (x << 16)) & 0x1f0000ff0000ffULL;
    x = (x | (x << 8)) & 0x100f00f00f00f00fULL;
    x = (x | (x << 4)) & 0x10c30c30c30c30c3ULL;
    x = (x | (x << 2)) & 0x1249249249249249ULL;
    return x;
}

static uint32_t compact21(uint64_t x) {
    x &= 0x1249249249249249ULL;
    x = (x | (x >> 2)) & 0x10c30c30c30c30c3ULL;
    x = (x | (x >> 4)) & 0x100f00f00f00f00fULL;
    x = (x | (x >> 8)) & 0x1f0000ff0000ffULL;
    x = (x | (x >> 16)) & 0x1f00000000ffffULL;
    x = (x | (x >> 32)) & 0x1fffffULL;
    return (uint32_t)x;
}

int spatial_map_morton_encode(SpatialCell cell, uint64_t* out) {
    if (!out) return SPATIAL_ERR_INVALID;
    if (!cell_in_range(cell)) return SPATIAL_ERR_RANGE;
    uint32_t bx = (uint32_t)(cell.x - SPATIAL_CELL_MIN);
    uint32_t by = (uint32_t)(cell.y - SPATIAL_CELL_MIN);
    uint32_t bz = (uint32_t)(cell.z - SPATIAL_CELL_MIN);
    *out = dilate21(bx) | (dilate21(by) << 1) | (dilate21(bz) << 2);
    return SPATIAL_OK;
}

int spatial_map_morton_decode(uint64_t morton, SpatialCell* out) {
    if (!out) return SPATIAL_ERR_INVALID;
    if (morton >> 63) return SPATIAL_ERR_RANGE; /* only 63 bits used */
    SpatialCell c;
    c.x = (int32_t)compact21(morton) + SPATIAL_CELL_MIN;
    c.y = (int32_t)compact21(morton >> 1) + SPATIAL_CELL_MIN;
    c.z = (int32_t)compact21(morton >> 2) + SPATIAL_CELL_MIN;
    *out = c;
    return SPATIAL_OK;
}

int spatial_map_quantize(const double point[3], const double origin[3],
                         double cell_size, SpatialCell* out) {
    if (!finite3(point) || !finite3(origin) || !out ||
        !isfinite(cell_size) || !(cell_size > 0.0)) {
        return SPATIAL_ERR_INVALID;
    }
    double q[3];
    for (int i = 0; i < 3; i++) {
        q[i] = floor((point[i] - origin[i]) / cell_size);
        if (!isfinite(q[i]) || q[i] < (double)SPATIAL_CELL_MIN ||
            q[i] > (double)SPATIAL_CELL_MAX) {
            return SPATIAL_ERR_RANGE;
        }
    }
    SpatialCell c = {(int32_t)q[0], (int32_t)q[1], (int32_t)q[2]};
    *out = c;
    return SPATIAL_OK;
}

/* ---- Grid store ---- */

void spatial_map_grid_init(SpatialGrid* grid) {
    if (grid) memset(grid, 0, sizeof(*grid));
}

/* Binary search: index of morton, or insertion point with *found=false. */
static size_t grid_lower_bound(const SpatialGrid* grid, uint64_t morton,
                               bool* found) {
    size_t lo = 0, hi = grid->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (grid->records[mid].morton < morton) lo = mid + 1;
        else hi = mid;
    }
    *found = lo < grid->count && grid->records[lo].morton == morton;
    return lo;
}

int spatial_map_grid_observe(SpatialGrid* grid, SpatialCell cell,
                             int log_odds_delta_q, uint32_t payload_id) {
    if (!grid || grid->count > SPATIAL_GRID_MAX_CELLS)
        return SPATIAL_ERR_INVALID;
    uint64_t morton;
    int rc = spatial_map_morton_encode(cell, &morton);
    if (rc != SPATIAL_OK) return rc;
    bool found;
    size_t idx = grid_lower_bound(grid, morton, &found);
    if (found) {
        SpatialCellRecord* rec = &grid->records[idx];
        if (payload_id != 0 && rec->payload_id != 0 &&
            rec->payload_id != payload_id) {
            return SPATIAL_ERR_CONFLICT;
        }
        long v = (long)rec->log_odds_q + (long)log_odds_delta_q;
        if (v > SPATIAL_LOG_ODDS_CLAMP) v = SPATIAL_LOG_ODDS_CLAMP;
        if (v < -SPATIAL_LOG_ODDS_CLAMP) v = -SPATIAL_LOG_ODDS_CLAMP;
        rec->log_odds_q = (int16_t)v;
        if (payload_id != 0) rec->payload_id = payload_id;
        return SPATIAL_OK;
    }
    if (grid->count >= SPATIAL_GRID_MAX_CELLS) return SPATIAL_ERR_FULL;
    memmove(&grid->records[idx + 1], &grid->records[idx],
            (grid->count - idx) * sizeof(SpatialCellRecord));
    long v = log_odds_delta_q;
    if (v > SPATIAL_LOG_ODDS_CLAMP) v = SPATIAL_LOG_ODDS_CLAMP;
    if (v < -SPATIAL_LOG_ODDS_CLAMP) v = -SPATIAL_LOG_ODDS_CLAMP;
    grid->records[idx].morton = morton;
    grid->records[idx].cell = cell;
    grid->records[idx].log_odds_q = (int16_t)v;
    grid->records[idx].payload_id = payload_id;
    grid->count++;
    return SPATIAL_OK;
}

const SpatialCellRecord* spatial_map_grid_get(const SpatialGrid* grid,
                                              SpatialCell cell) {
    if (!grid) return NULL;
    uint64_t morton;
    if (spatial_map_morton_encode(cell, &morton) != SPATIAL_OK) return NULL;
    bool found;
    size_t idx = grid_lower_bound(grid, morton, &found);
    return found ? &grid->records[idx] : NULL;
}

SpatialOccupancy spatial_map_grid_classify(const SpatialGrid* grid,
                                           SpatialCell cell) {
    const SpatialCellRecord* rec = spatial_map_grid_get(grid, cell);
    if (!rec) return SPATIAL_UNKNOWN;
    if (rec->log_odds_q >= SPATIAL_OCCUPIED_AT) return SPATIAL_OCCUPIED;
    if (rec->log_odds_q <= SPATIAL_FREE_AT) return SPATIAL_FREE;
    return SPATIAL_UNKNOWN; /* weak evidence is not a classification */
}

int spatial_map_grid_neighbor_count(const SpatialGrid* grid,
                                    SpatialCell cell, bool face6,
                                    size_t* out) {
    if (!grid || !out) return SPATIAL_ERR_INVALID;
    if (!cell_in_range(cell)) return SPATIAL_ERR_RANGE;
    size_t n = 0;
    for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++)
            for (int dz = -1; dz <= 1; dz++) {
                int manhattan = (dx != 0) + (dy != 0) + (dz != 0);
                if (manhattan == 0) continue;
                if (face6 && manhattan != 1) continue;
                SpatialCell c = {cell.x + dx, cell.y + dy, cell.z + dz};
                if (!cell_in_range(c)) continue;
                if (spatial_map_grid_get(grid, c)) n++;
            }
    *out = n;
    return SPATIAL_OK;
}

int spatial_map_grid_box_query(const SpatialGrid* grid, SpatialCell lo,
                               SpatialCell hi, SpatialCellRecord* out,
                               size_t cap, SpatialBoxResult* result) {
    if (!grid || !result || (cap > 0 && !out)) return SPATIAL_ERR_INVALID;
    if (!cell_in_range(lo) || !cell_in_range(hi)) return SPATIAL_ERR_RANGE;
    if (lo.x > hi.x || lo.y > hi.y || lo.z > hi.z)
        return SPATIAL_ERR_INVALID;
    SpatialBoxResult r = {0, 0, false};
    for (size_t i = 0; i < grid->count; i++) {
        SpatialCell c = grid->records[i].cell;
        if (c.x < lo.x || c.x > hi.x || c.y < lo.y || c.y > hi.y ||
            c.z < lo.z || c.z > hi.z)
            continue;
        r.matched++;
        if (r.copied < cap) out[r.copied++] = grid->records[i];
    }
    r.truncated = r.matched > r.copied;
    *result = r;
    return SPATIAL_OK;
}

uint64_t spatial_map_grid_digest(const SpatialGrid* grid) {
    uint64_t h = 1469598103934665603ULL; /* FNV-1a offset basis */
    if (!grid) return h;
    for (size_t i = 0; i < grid->count; i++) {
        uint64_t words[3] = {grid->records[i].morton,
                             (uint64_t)(uint16_t)grid->records[i].log_odds_q,
                             grid->records[i].payload_id};
        for (int w = 0; w < 3; w++)
            for (int b = 0; b < 8; b++) {
                h ^= (words[w] >> (8 * b)) & 0xffULL;
                h *= 1099511628211ULL;
            }
    }
    return h;
}

/* ---- Barycentric ---- */

int spatial_map_barycentric3(const double v[3][3], const double p[3],
                             double lambda[3]) {
    if (!v || !finite3(p) || !lambda) return SPATIAL_ERR_INVALID;
    for (int i = 0; i < 3; i++)
        if (!finite3(v[i])) return SPATIAL_ERR_INVALID;
    double e0[3], e1[3], w[3];
    for (int i = 0; i < 3; i++) {
        e0[i] = v[1][i] - v[0][i];
        e1[i] = v[2][i] - v[0][i];
        w[i] = p[i] - v[0][i];
    }
    double a = dot3(e0, e0), b = dot3(e0, e1), c = dot3(e1, e1);
    double det = a * c - b * b;
    double scale = a * c;
    if (!(scale > 0.0) || !(det > 1e-12 * scale))
        return SPATIAL_ERR_DEGENERATE;
    double d0 = dot3(w, e0), d1 = dot3(w, e1);
    double l1 = (c * d0 - b * d1) / det;
    double l2 = (a * d1 - b * d0) / det;
    double out[3] = {1.0 - l1 - l2, l1, l2};
    if (!isfinite(out[0]) || !isfinite(out[1]) || !isfinite(out[2]))
        return SPATIAL_ERR_DEGENERATE;
    memcpy(lambda, out, sizeof(out));
    return SPATIAL_OK;
}

static double det3(double m[3][3]) {
    return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) -
           m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
           m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

int spatial_map_barycentric4(const double v[4][3], const double p[3],
                             double lambda[4]) {
    if (!v || !finite3(p) || !lambda) return SPATIAL_ERR_INVALID;
    for (int i = 0; i < 4; i++)
        if (!finite3(v[i])) return SPATIAL_ERR_INVALID;
    /* Columns are edge vectors v1-v0, v2-v0, v3-v0. */
    double m[3][3];
    double norm_prod = 1.0;
    for (int col = 0; col < 3; col++) {
        double sq = 0.0;
        for (int row = 0; row < 3; row++) {
            m[row][col] = v[col + 1][row] - v[0][row];
            sq += m[row][col] * m[row][col];
        }
        norm_prod *= sqrt(sq);
    }
    double det = det3(m);
    if (!(norm_prod > 0.0) || !(fabs(det) > 1e-12 * norm_prod))
        return SPATIAL_ERR_DEGENERATE;
    double w[3] = {p[0] - v[0][0], p[1] - v[0][1], p[2] - v[0][2]};
    double out[4];
    double sum = 0.0;
    for (int col = 0; col < 3; col++) {
        double mc[3][3];
        memcpy(mc, m, sizeof(mc));
        for (int row = 0; row < 3; row++) mc[row][col] = w[row];
        out[col + 1] = det3(mc) / det;
        sum += out[col + 1];
    }
    out[0] = 1.0 - sum;
    for (int i = 0; i < 4; i++)
        if (!isfinite(out[i])) return SPATIAL_ERR_DEGENERATE;
    memcpy(lambda, out, sizeof(out));
    return SPATIAL_OK;
}

int spatial_map_tet_quality(const double v[4][3], double* quality) {
    if (!v || !quality) return SPATIAL_ERR_INVALID;
    for (int i = 0; i < 4; i++)
        if (!finite3(v[i])) return SPATIAL_ERR_INVALID;
    double m[3][3];
    for (int col = 0; col < 3; col++)
        for (int row = 0; row < 3; row++)
            m[row][col] = v[col + 1][row] - v[0][row];
    double volume = fabs(det3(m)) / 6.0;
    double edge_sq_sum = 0.0;
    for (int i = 0; i < 4; i++)
        for (int j = i + 1; j < 4; j++) {
            double d[3] = {v[i][0] - v[j][0], v[i][1] - v[j][1],
                           v[i][2] - v[j][2]};
            edge_sq_sum += dot3(d, d);
        }
    if (!(volume > 0.0) || !(edge_sq_sum > 0.0))
        return SPATIAL_ERR_DEGENERATE;
    double q = 12.0 * pow(3.0 * volume, 2.0 / 3.0) / edge_sq_sum;
    if (!isfinite(q) || q <= 0.0) return SPATIAL_ERR_DEGENERATE;
    if (q > 1.0) q = 1.0; /* rounding on a regular tet */
    *quality = q;
    return SPATIAL_OK;
}

/* ---- Icosahedral faces ---- */

static void ico_vertices(double v[12][3]) {
    const double t = (1.0 + sqrt(5.0)) / 2.0;
    const double raw[12][3] = {
        {-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0},
        {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
        {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
    memcpy(v, raw, sizeof(raw));
}

static const int ico_faces[SPATIAL_ICO_FACES][3] = {
    {0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11},
    {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
    {3, 9, 4},  {3, 4, 2}, {3, 2, 6},  {3, 6, 8},  {3, 8, 9},
    {4, 9, 5},  {2, 4, 11}, {6, 2, 10}, {8, 6, 7},  {9, 8, 1}};

int spatial_map_dir_to_face(const double dir[3], int* face) {
    if (!face) return SPATIAL_ERR_INVALID;
    double d[3];
    int rc = normalize3(dir, d);
    if (rc != SPATIAL_OK) return rc;
    double v[12][3];
    ico_vertices(v);
    /* d lies in face f's cone iff d = sum lambda_i v_i, lambda_i >= 0.
     * Pick the face whose smallest lambda is largest (most interior);
     * ties on shared edges resolve to the lowest face id. */
    int best = -1;
    double best_min = -1e30;
    for (int f = 0; f < SPATIAL_ICO_FACES; f++) {
        double tri[3][3];
        for (int i = 0; i < 3; i++)
            memcpy(tri[i], v[ico_faces[f][i]], sizeof(tri[i]));
        /* Solve with the tet solver: apex at origin. */
        double tet[4][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
        memcpy(tet[1], tri[0], sizeof(tet[1]));
        memcpy(tet[2], tri[1], sizeof(tet[2]));
        memcpy(tet[3], tri[2], sizeof(tet[3]));
        double lambda[4];
        if (spatial_map_barycentric4((const double (*)[3])tet, d, lambda) !=
            SPATIAL_OK)
            continue;
        double mn = lambda[1];
        if (lambda[2] < mn) mn = lambda[2];
        if (lambda[3] < mn) mn = lambda[3];
        if (mn > best_min) {
            best_min = mn;
            best = f;
        }
    }
    if (best < 0 || best_min < -1e-9) return SPATIAL_ERR_DEGENERATE;
    *face = best;
    return SPATIAL_OK;
}

int spatial_map_face_center(int face, double dir_out[3]) {
    if (!dir_out || face < 0 || face >= SPATIAL_ICO_FACES)
        return SPATIAL_ERR_INVALID;
    double v[12][3];
    ico_vertices(v);
    double sum[3] = {0, 0, 0};
    for (int i = 0; i < 3; i++)
        for (int k = 0; k < 3; k++) sum[k] += v[ico_faces[face][i]][k];
    return normalize3(sum, dir_out);
}

int spatial_map_face_neighbors(int face, int out[3]) {
    if (!out || face < 0 || face >= SPATIAL_ICO_FACES)
        return SPATIAL_ERR_INVALID;
    int found[3];
    int n = 0;
    for (int f = 0; f < SPATIAL_ICO_FACES; f++) {
        if (f == face) continue;
        int shared = 0;
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++)
                if (ico_faces[face][i] == ico_faces[f][j]) shared++;
        if (shared == 2) {
            if (n >= 3) return SPATIAL_ERR_DEGENERATE;
            found[n++] = f;
        }
    }
    if (n != 3) return SPATIAL_ERR_DEGENERATE;
    memcpy(out, found, sizeof(found)); /* ascending by construction */
    return SPATIAL_OK;
}

/* ---- Spherical ---- */

int spatial_map_angular_distance(const double a[3], const double b[3],
                                 double* radians) {
    if (!radians) return SPATIAL_ERR_INVALID;
    double ua[3], ub[3];
    int rc = normalize3(a, ua);
    if (rc != SPATIAL_OK) return rc;
    rc = normalize3(b, ub);
    if (rc != SPATIAL_OK) return rc;
    double d = dot3(ua, ub);
    if (d > 1.0) d = 1.0;
    if (d < -1.0) d = -1.0;
    *radians = acos(d);
    return SPATIAL_OK;
}

int spatial_map_slerp(const double a[3], const double b[3], double t,
                      double out[3]) {
    if (!out || !isfinite(t) || t < 0.0 || t > 1.0)
        return SPATIAL_ERR_INVALID;
    double ua[3], ub[3];
    int rc = normalize3(a, ua);
    if (rc != SPATIAL_OK) return rc;
    rc = normalize3(b, ub);
    if (rc != SPATIAL_OK) return rc;
    double d = dot3(ua, ub);
    if (d > 1.0) d = 1.0;
    if (d < -1.0 + 1e-12) return SPATIAL_ERR_DEGENERATE; /* antipodal */
    double result[3];
    if (d > 1.0 - 1e-12) { /* same direction: lerp then normalize */
        for (int i = 0; i < 3; i++) result[i] = ua[i] + t * (ub[i] - ua[i]);
        return normalize3(result, out);
    }
    double theta = acos(d);
    double s = sin(theta);
    double wa = sin((1.0 - t) * theta) / s;
    double wb = sin(t * theta) / s;
    for (int i = 0; i < 3; i++) result[i] = wa * ua[i] + wb * ub[i];
    return normalize3(result, out);
}

/* ---- Hex ---- */

static const int32_t hex_dirs[6][2] = {{1, 0}, {1, -1}, {0, -1},
                                       {-1, 0}, {-1, 1}, {0, 1}};

int spatial_map_hex_distance(SpatialHex a, SpatialHex b, int32_t* out) {
    if (!out) return SPATIAL_ERR_INVALID;
    int64_t dq = (int64_t)a.q - b.q;
    int64_t dr = (int64_t)a.r - b.r;
    int64_t ds = -dq - dr;
    int64_t m = llabs(dq);
    if (llabs(dr) > m) m = llabs(dr);
    if (llabs(ds) > m) m = llabs(ds);
    if (m > INT32_MAX) return SPATIAL_ERR_RANGE;
    *out = (int32_t)m;
    return SPATIAL_OK;
}

int spatial_map_hex_neighbor(SpatialHex h, int dir, SpatialHex* out) {
    if (!out || dir < 0 || dir > 5) return SPATIAL_ERR_INVALID;
    int64_t q = (int64_t)h.q + hex_dirs[dir][0];
    int64_t r = (int64_t)h.r + hex_dirs[dir][1];
    if (q < INT32_MIN || q > INT32_MAX || r < INT32_MIN || r > INT32_MAX)
        return SPATIAL_ERR_RANGE;
    out->q = (int32_t)q;
    out->r = (int32_t)r;
    return SPATIAL_OK;
}

SpatialHex spatial_map_hex_rotate60(SpatialHex h) {
    /* Cube (q, -q-r, r) -> (-r, -q, q+r) in (x,y,z); axial (q',r') =
     * (-r, q+r). Six applications are the identity. */
    SpatialHex out;
    out.q = -h.r;
    out.r = h.q + h.r;
    return out;
}
