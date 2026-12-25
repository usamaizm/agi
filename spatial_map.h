#ifndef SPATIAL_MAP_H
#define SPATIAL_MAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*
 * Spatial mapping slice 1: regular 3D grid substrate plus the
 * tetrahedral / spherical / triangular-hexagonal layer above it.
 * (Distinct from the stock `spatial` landmark module.)
 *
 * Cartesian cells are the storage substrate: integer (x,y,z) addresses,
 * Morton (Z-order) keys whose prefixes are ancestor cubes, a sparse
 * sorted store, and log-odds occupancy evidence where occupied, free,
 * and unknown stay distinct (unknown is not free). Above that sit
 * barycentric coordinates (triangle/tetrahedron), icosahedral face
 * addressing for directions, hex axial algebra, and spherical helpers.
 *
 * Everything fails closed: out-of-range cells, degenerate simplices,
 * non-finite input, and antipodal slerp are rejected with outputs
 * untouched. Infrastructure beside node_bus/platonic, not a registered
 * module; no production caller yet, no mesh generation, no geodesic
 * refinement below icosahedral face level in this slice.
 */

#define SPATIAL_GRID_MAX_CELLS 1024
#define SPATIAL_CELL_MIN (-1048576) /* -2^20; 21 bits/axis with bias */
#define SPATIAL_CELL_MAX 1048575    /*  2^20 - 1 */
#define SPATIAL_LOG_ODDS_CLAMP 500  /* log-odds x100, clamped to +-5.00 */
#define SPATIAL_OCCUPIED_AT 100     /* >= +1.00 log-odds: occupied */
#define SPATIAL_FREE_AT (-100)      /* <= -1.00 log-odds: free */
#define SPATIAL_ICO_FACES 20

typedef enum {
    SPATIAL_OK = 0,
    SPATIAL_ERR_INVALID = -1,
    SPATIAL_ERR_RANGE = -2,
    SPATIAL_ERR_FULL = -3,
    SPATIAL_ERR_DEGENERATE = -4,
    SPATIAL_ERR_CONFLICT = -5
} SpatialStatus;

typedef struct {
    int32_t x, y, z;
} SpatialCell;

typedef enum {
    SPATIAL_UNKNOWN = 0,
    SPATIAL_OCCUPIED = 1,
    SPATIAL_FREE = 2
} SpatialOccupancy;

typedef struct {
    uint64_t morton;
    SpatialCell cell;
    int16_t log_odds_q;
    uint32_t payload_id; /* 0 = none; an id, never a pointer */
} SpatialCellRecord;

typedef struct {
    size_t count;
    SpatialCellRecord records[SPATIAL_GRID_MAX_CELLS]; /* Morton-sorted */
} SpatialGrid;

typedef struct {
    size_t matched;
    size_t copied;
    bool truncated;
} SpatialBoxResult;

typedef struct {
    int32_t q, r; /* axial; cube s = -q-r */
} SpatialHex;

void spatial_map_grid_init(SpatialGrid* grid);
int spatial_map_morton_encode(SpatialCell cell, uint64_t* out);
int spatial_map_morton_decode(uint64_t morton, SpatialCell* out);

/* floor((p-origin)/cell_size) per axis; floor, not truncation. */
int spatial_map_quantize(const double point[3], const double origin[3],
                         double cell_size, SpatialCell* out);

/* Insert/update log-odds evidence (x100, clamped). payload_id 0 leaves
 * any existing payload; a conflicting nonzero payload is rejected
 * with no state change. */
int spatial_map_grid_observe(SpatialGrid* grid, SpatialCell cell,
                             int log_odds_delta_q, uint32_t payload_id);
const SpatialCellRecord* spatial_map_grid_get(const SpatialGrid* grid,
                                              SpatialCell cell);
SpatialOccupancy spatial_map_grid_classify(const SpatialGrid* grid,
                                           SpatialCell cell);

/* face6=true: 6-connectivity; false: full 26-cell shell. */
int spatial_map_grid_neighbor_count(const SpatialGrid* grid,
                                    SpatialCell cell, bool face6,
                                    size_t* out);

/* Exact inclusive box query; truncation reported, never silent. */
int spatial_map_grid_box_query(const SpatialGrid* grid, SpatialCell lo,
                               SpatialCell hi, SpatialCellRecord* out,
                               size_t cap, SpatialBoxResult* result);

uint64_t spatial_map_grid_digest(const SpatialGrid* grid);

/* Barycentric weights; sum to 1; inside iff all in [0,1]. A negative
 * lambda[i] in the tet case names the crossed face opposite vertex i.
 * Degenerate simplices rejected, output untouched. */
int spatial_map_barycentric3(const double v[3][3], const double p[3],
                             double lambda[3]);
int spatial_map_barycentric4(const double v[4][3], const double p[3],
                             double lambda[4]);

/* Mean-ratio tet quality in (0,1]; 1 regular, near 0 sliver. */
int spatial_map_tet_quality(const double v[4][3], double* quality);

/* Direction -> icosahedral face 0..19 (level 0, normalized internally). */
int spatial_map_dir_to_face(const double dir[3], int* face);
int spatial_map_face_center(int face, double dir_out[3]);
int spatial_map_face_neighbors(int face, int out[3]); /* ascending */

int spatial_map_slerp(const double a[3], const double b[3], double t,
                      double out[3]);
int spatial_map_angular_distance(const double a[3], const double b[3],
                                 double* radians);

int spatial_map_hex_distance(SpatialHex a, SpatialHex b, int32_t* out);
int spatial_map_hex_neighbor(SpatialHex h, int dir, SpatialHex* out);
SpatialHex spatial_map_hex_rotate60(SpatialHex h);

#endif /* SPATIAL_MAP_H */
