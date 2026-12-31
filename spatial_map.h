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
 * module; production caller is explicit one-shot spatial observe/query
 * with unknown-cell abstention, no mesh generation. Geodesic
 * refinement subdivides each icosahedral face into four spherical
 * triangles per level (edge midpoints reprojected to the sphere).
 */

#define SPATIAL_GRID_MAX_CELLS 1024
#define SPATIAL_CELL_MIN (-1048576) /* -2^20; 21 bits/axis with bias */
#define SPATIAL_CELL_MAX 1048575    /*  2^20 - 1 */
#define SPATIAL_LOG_ODDS_CLAMP 500  /* log-odds x100, clamped to +-5.00 */
#define SPATIAL_OCCUPIED_AT 100     /* >= +1.00 log-odds: occupied */
#define SPATIAL_FREE_AT (-100)      /* <= -1.00 log-odds: free */
#define SPATIAL_ICO_FACES 20
#define SPATIAL_GEO_MAX_LEVEL 12 /* 20 * 4^12 cells; path fits 24 bits */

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

/* Geodesic cell: an icosahedral face refined `level` times. `path`
 * holds one base-4 child digit per level, first subdivision most
 * significant, so parent is path >> 2 and appending child c is
 * (path << 2) | c. Children of corners (A,B,C): 0 = A corner,
 * 1 = B corner, 2 = C corner, 3 = central inverted triangle.
 * Level 0 is the face itself (path 0). Cells are spherical
 * triangles; shared edges are great-circle arcs, and subdivision
 * points on a face edge coincide from both sides, so edge
 * neighbours exist across face boundaries at every level. */
typedef struct {
    uint8_t face;  /* 0..19 */
    uint8_t level; /* 0..SPATIAL_GEO_MAX_LEVEL */
    uint32_t path; /* < 4^level */
} SpatialGeoCell;

/* Total cells at a level: 20 * 4^level. */
int spatial_map_geo_cell_count(int level, uint64_t* out);

/* Direction -> containing cell at `level`. Boundary ties resolve
 * deterministically (corner children before central, lowest face
 * first); a boundary direction is contained by every cell sharing
 * that edge, but locate always returns the same one. */
int spatial_map_geo_locate(const double dir[3], int level,
                           SpatialGeoCell* out);

int spatial_map_geo_corners(SpatialGeoCell cell, double corners[3][3]);
int spatial_map_geo_center(SpatialGeoCell cell, double dir_out[3]);

/* True iff direction lies in the closed spherical triangle. */
int spatial_map_geo_contains(SpatialGeoCell cell, const double dir[3],
                             bool* out);

/* Max angular distance centre->corner: every contained direction
 * is within this many radians of the centre. Shrinks ~2x/level. */
int spatial_map_geo_angular_radius(SpatialGeoCell cell, double* radians);

/* Spherical excess area in steradians; cells at one level tile
 * the sphere, so their areas sum to 4*pi. */
int spatial_map_geo_area(SpatialGeoCell cell, double* steradians);

int spatial_map_geo_parent(SpatialGeoCell cell, SpatialGeoCell* out);
int spatial_map_geo_child(SpatialGeoCell cell, int child,
                          SpatialGeoCell* out);
int spatial_map_geo_ancestor(SpatialGeoCell cell, int level,
                             SpatialGeoCell* out);
bool spatial_map_geo_is_ancestor(SpatialGeoCell ancestor,
                                 SpatialGeoCell cell);
bool spatial_map_geo_equal(SpatialGeoCell a, SpatialGeoCell b);

/* Edge neighbour: edge e (0..2) is opposite corner e. The result
 * shares exactly that edge, at the same level, possibly on another
 * face; neighbour-of-neighbour across the shared edge is identity. */
int spatial_map_geo_neighbor(SpatialGeoCell cell, int edge,
                             SpatialGeoCell* out);

/* Packed key: level (4 bits) | face (5 bits) | path (24 bits).
 * Keys sort by level, then face, then path; descendants of a cell
 * form a contiguous path range at any deeper level. */
int spatial_map_geo_encode(SpatialGeoCell cell, uint64_t* out);
int spatial_map_geo_decode(uint64_t key, SpatialGeoCell* out);

int spatial_map_slerp(const double a[3], const double b[3], double t,
                      double out[3]);
int spatial_map_angular_distance(const double a[3], const double b[3],
                                 double* radians);

int spatial_map_hex_distance(SpatialHex a, SpatialHex b, int32_t* out);
int spatial_map_hex_neighbor(SpatialHex h, int dir, SpatialHex* out);
SpatialHex spatial_map_hex_rotate60(SpatialHex h);

#endif /* SPATIAL_MAP_H */
