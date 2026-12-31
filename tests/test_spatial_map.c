#include "spatial_map.h"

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

static bool near(double a, double b, double eps) { return fabs(a - b) <= eps; }

int main(void) {
    /* Morton round-trip incl. negatives and extremes. */
    const SpatialCell cells[] = {{0, 0, 0},
                                 {-1, -1, -1},
                                 {1, -2, 3},
                                 {SPATIAL_CELL_MIN, SPATIAL_CELL_MAX, 0},
                                 {SPATIAL_CELL_MAX, SPATIAL_CELL_MIN, -7}};
    for (size_t i = 0; i < sizeof(cells) / sizeof(cells[0]); i++) {
        uint64_t m = 0;
        SpatialCell back = {9, 9, 9};
        CHECK(spatial_map_morton_encode(cells[i], &m) == SPATIAL_OK,
              "morton encode");
        CHECK(spatial_map_morton_decode(m, &back) == SPATIAL_OK,
              "morton decode");
        CHECK(back.x == cells[i].x && back.y == cells[i].y &&
                  back.z == cells[i].z,
              "morton round-trip exact");
    }
    uint64_t m;
    SpatialCell oob = {SPATIAL_CELL_MAX + 1, 0, 0};
    CHECK(spatial_map_morton_encode(oob, &m) == SPATIAL_ERR_RANGE,
          "morton out of range rejected");

    /* Quantize: floor, not truncation, for negatives. */
    SpatialCell qc;
    const double origin[3] = {0, 0, 0};
    const double p1[3] = {-0.1, 0.9, 2.0};
    CHECK(spatial_map_quantize(p1, origin, 1.0, &qc) == SPATIAL_OK &&
              qc.x == -1 && qc.y == 0 && qc.z == 2,
          "quantize floors negatives");
    const double pnan[3] = {NAN, 0, 0};
    CHECK(spatial_map_quantize(pnan, origin, 1.0, &qc) ==
              SPATIAL_ERR_INVALID,
          "quantize rejects NaN");
    CHECK(spatial_map_quantize(p1, origin, 0.0, &qc) ==
              SPATIAL_ERR_INVALID,
          "quantize rejects zero cell size");

    /* Grid: unknown != free; evidence accumulates and clamps. */
    static SpatialGrid grid;
    spatial_map_grid_init(&grid);
    SpatialCell a = {0, 0, 0}, b = {1, 0, 0}, c = {0, 1, 1};
    CHECK(spatial_map_grid_classify(&grid, a) == SPATIAL_UNKNOWN,
          "unobserved is unknown, not free");
    CHECK(spatial_map_grid_observe(&grid, a, 60, 7) == SPATIAL_OK,
          "observe weak");
    CHECK(spatial_map_grid_classify(&grid, a) == SPATIAL_UNKNOWN,
          "weak evidence still unknown");
    CHECK(spatial_map_grid_observe(&grid, a, 60, 7) == SPATIAL_OK,
          "observe more");
    CHECK(spatial_map_grid_classify(&grid, a) == SPATIAL_OCCUPIED,
          "crossed threshold occupied");
    CHECK(spatial_map_grid_observe(&grid, a, 100000, 0) == SPATIAL_OK,
          "observe huge");
    const SpatialCellRecord* rec = spatial_map_grid_get(&grid, a);
    CHECK(rec && rec->log_odds_q == SPATIAL_LOG_ODDS_CLAMP,
          "log-odds clamped");
    CHECK(rec && rec->payload_id == 7, "payload kept");
    CHECK(spatial_map_grid_observe(&grid, a, -1, 8) ==
              SPATIAL_ERR_CONFLICT,
          "payload conflict rejected");
    rec = spatial_map_grid_get(&grid, a);
    CHECK(rec && rec->log_odds_q == SPATIAL_LOG_ODDS_CLAMP,
          "conflict left state untouched");
    CHECK(spatial_map_grid_observe(&grid, b, -250, 0) == SPATIAL_OK,
          "observe free");
    CHECK(spatial_map_grid_classify(&grid, b) == SPATIAL_FREE, "free cell");
    CHECK(spatial_map_grid_observe(&grid, c, 200, 0) == SPATIAL_OK,
          "observe diagonal");

    size_t n = 99;
    CHECK(spatial_map_grid_neighbor_count(&grid, a, true, &n) ==
                  SPATIAL_OK &&
              n == 1,
          "face neighbours exact");
    CHECK(spatial_map_grid_neighbor_count(&grid, a, false, &n) ==
                  SPATIAL_OK &&
              n == 2,
          "26-shell neighbours exact");

    /* Box query: exact count, truncation reported. */
    SpatialCellRecord buf[2];
    SpatialBoxResult res;
    SpatialCell lo = {-1, -1, -1}, hi = {2, 2, 2};
    CHECK(spatial_map_grid_box_query(&grid, lo, hi, buf, 2, &res) ==
                  SPATIAL_OK &&
              res.matched == 3 && res.copied == 2 && res.truncated,
          "box query truncation reported");
    CHECK(spatial_map_grid_box_query(&grid, hi, lo, buf, 2, &res) ==
              SPATIAL_ERR_INVALID,
          "inverted box rejected");

    /* Digest deterministic under insertion order. */
    static SpatialGrid grid2;
    spatial_map_grid_init(&grid2);
    spatial_map_grid_observe(&grid2, c, 200, 0);
    spatial_map_grid_observe(&grid2, b, -250, 0);
    spatial_map_grid_observe(&grid2, a, SPATIAL_LOG_ODDS_CLAMP, 7);
    CHECK(spatial_map_grid_digest(&grid) ==
              spatial_map_grid_digest(&grid2),
          "digest order-independent");

    /* Barycentric triangle: centroid, vertex, outside, degenerate. */
    const double tri[3][3] = {{0, 0, 0}, {3, 0, 0}, {0, 3, 0}};
    double lam[3] = {-9, -9, -9};
    const double centroid[3] = {1, 1, 0};
    CHECK(spatial_map_barycentric3(tri, centroid, lam) == SPATIAL_OK &&
              near(lam[0], 1.0 / 3, 1e-12) && near(lam[1], 1.0 / 3, 1e-12) &&
              near(lam[2], 1.0 / 3, 1e-12),
          "triangle centroid thirds");
    const double outside[3] = {4, 4, 0};
    CHECK(spatial_map_barycentric3(tri, outside, lam) == SPATIAL_OK &&
              lam[0] < 0.0,
          "outside point negative lambda0");
    const double degen[3][3] = {{0, 0, 0}, {1, 0, 0}, {2, 0, 0}};
    lam[0] = lam[1] = lam[2] = -9;
    CHECK(spatial_map_barycentric3(degen, centroid, lam) ==
                  SPATIAL_ERR_DEGENERATE &&
              lam[0] == -9,
          "degenerate triangle rejected, output untouched");

    /* Barycentric tet: centroid quarters, reconstruction, sliver. */
    const double tet[4][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    double lam4[4];
    const double tc[3] = {0.25, 0.25, 0.25};
    CHECK(spatial_map_barycentric4(tet, tc, lam4) == SPATIAL_OK,
          "tet centroid ok");
    for (int i = 0; i < 4; i++)
        CHECK(near(lam4[i], 0.25, 1e-12), "tet centroid quarters");
    const double tp[3] = {0.1, 0.2, 0.3};
    CHECK(spatial_map_barycentric4(tet, tp, lam4) == SPATIAL_OK,
          "tet point ok");
    double recon[3] = {0, 0, 0};
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 3; k++) recon[k] += lam4[i] * tet[i][k];
    CHECK(near(recon[0], tp[0], 1e-12) && near(recon[1], tp[1], 1e-12) &&
              near(recon[2], tp[2], 1e-12),
          "tet reconstruction identity");

    double quality = -1;
    const double regular[4][3] = {{1, 1, 1}, {1, -1, -1}, {-1, 1, -1},
                                  {-1, -1, 1}};
    CHECK(spatial_map_tet_quality(regular, &quality) == SPATIAL_OK &&
              near(quality, 1.0, 1e-9),
          "regular tet quality 1");
    const double sliver[4][3] = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0},
                                 {0.5, 0.5, 1e-6}};
    CHECK(spatial_map_tet_quality(sliver, &quality) == SPATIAL_OK &&
              quality < 0.01,
          "sliver tet quality near 0");

    /* Icosahedral faces: centre re-addresses itself; neighbours
     * symmetric, exactly 3 each. */
    for (int f = 0; f < SPATIAL_ICO_FACES; f++) {
        double center[3];
        int back = -1;
        CHECK(spatial_map_face_center(f, center) == SPATIAL_OK,
              "face centre ok");
        double norm = sqrt(center[0] * center[0] + center[1] * center[1] +
                           center[2] * center[2]);
        CHECK(near(norm, 1.0, 1e-12), "face centre unit");
        CHECK(spatial_map_dir_to_face(center, &back) == SPATIAL_OK &&
                  back == f,
              "face centre re-addresses itself");
        int nb[3];
        CHECK(spatial_map_face_neighbors(f, nb) == SPATIAL_OK,
              "face neighbours ok");
        for (int i = 0; i < 3; i++) {
            int nb2[3];
            CHECK(spatial_map_face_neighbors(nb[i], nb2) == SPATIAL_OK,
                  "neighbour neighbours ok");
            bool symmetric = nb2[0] == f || nb2[1] == f || nb2[2] == f;
            CHECK(symmetric, "face neighbour symmetry");
        }
    }
    int face;
    const double zero[3] = {0, 0, 0};
    CHECK(spatial_map_dir_to_face(zero, &face) == SPATIAL_ERR_INVALID,
          "zero direction rejected");

    /* Slerp: endpoints, midpoint equidistant, antipodal rejected. */
    const double ex[3] = {1, 0, 0}, ey[3] = {0, 1, 0}, negx[3] = {-1, 0, 0};
    double out[3];
    CHECK(spatial_map_slerp(ex, ey, 0.0, out) == SPATIAL_OK &&
              near(out[0], 1.0, 1e-12) && near(out[1], 0.0, 1e-12),
          "slerp start exact");
    CHECK(spatial_map_slerp(ex, ey, 1.0, out) == SPATIAL_OK &&
              near(out[0], 0.0, 1e-12) && near(out[1], 1.0, 1e-12),
          "slerp end exact");
    CHECK(spatial_map_slerp(ex, ey, 0.5, out) == SPATIAL_OK, "slerp mid");
    double d1, d2;
    CHECK(spatial_map_angular_distance(ex, out, &d1) == SPATIAL_OK &&
              spatial_map_angular_distance(out, ey, &d2) == SPATIAL_OK &&
              near(d1, d2, 1e-12),
          "slerp midpoint equidistant");
    out[0] = out[1] = out[2] = -9;
    CHECK(spatial_map_slerp(ex, negx, 0.5, out) ==
                  SPATIAL_ERR_DEGENERATE &&
              out[0] == -9,
          "antipodal slerp rejected, output untouched");

    /* Hex: distance, neighbour ring, rotation group law. */
    SpatialHex h0 = {0, 0}, h1 = {2, -1};
    int32_t dist;
    CHECK(spatial_map_hex_distance(h0, h1, &dist) == SPATIAL_OK &&
              dist == 2,
          "hex distance exact");
    for (int dir = 0; dir < 6; dir++) {
        SpatialHex nb;
        CHECK(spatial_map_hex_neighbor(h0, dir, &nb) == SPATIAL_OK &&
                  spatial_map_hex_distance(h0, nb, &dist) == SPATIAL_OK &&
                  dist == 1,
              "hex neighbour at distance 1");
    }
    SpatialHex rot = h1;
    for (int i = 0; i < 6; i++) rot = spatial_map_hex_rotate60(rot);
    CHECK(rot.q == h1.q && rot.r == h1.r, "rotate60^6 identity");
    SpatialHex rot1 = spatial_map_hex_rotate60(h1);
    CHECK(spatial_map_hex_distance(h0, rot1, &dist) == SPATIAL_OK &&
              dist == 2,
          "rotation preserves distance");
    SpatialHex dummy;
    CHECK(spatial_map_hex_neighbor(h0, 6, &dummy) == SPATIAL_ERR_INVALID,
          "hex bad direction rejected");

    /* Geodesic refinement: counts, locate/contains, tiling area,
     * parent/child/ancestor, neighbours, encode/decode. */
    uint64_t count = 0;
    CHECK(spatial_map_geo_cell_count(0, &count) == SPATIAL_OK &&
              count == 20,
          "geo level0 count 20");
    CHECK(spatial_map_geo_cell_count(3, &count) == SPATIAL_OK &&
              count == 20 * 64,
          "geo level3 count");
    CHECK(spatial_map_geo_cell_count(SPATIAL_GEO_MAX_LEVEL + 1, &count) ==
              SPATIAL_ERR_INVALID,
          "geo level too deep rejected");
    CHECK(spatial_map_geo_cell_count(-1, &count) == SPATIAL_ERR_INVALID,
          "geo negative level rejected");

    /* Deterministic pseudo-random directions (LCG, no rand()). */
    uint64_t rng = 0x9e3779b97f4a7c15ULL;
    double prev_radius = 1e30;
    for (int level = 0; level <= 6; level++) {
        double worst_radius = 0.0;
        for (int trial = 0; trial < 200; trial++) {
            double dir[3];
            for (int k = 0; k < 3; k++) {
                rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
                dir[k] = (double)(rng >> 11) / 9007199254740992.0 * 2.0 - 1.0;
            }
            if (dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2] < 0.01)
                continue;
            SpatialGeoCell cell;
            CHECK(spatial_map_geo_locate(dir, level, &cell) == SPATIAL_OK &&
                      cell.level == level,
                  "geo locate ok");
            bool inside = false;
            CHECK(spatial_map_geo_contains(cell, dir, &inside) ==
                          SPATIAL_OK &&
                      inside,
                  "geo located cell contains direction");
            double center[3], radius = 0.0, cdist = 0.0;
            CHECK(spatial_map_geo_center(cell, center) == SPATIAL_OK,
                  "geo centre ok");
            SpatialGeoCell back;
            CHECK(spatial_map_geo_locate(center, level, &back) ==
                          SPATIAL_OK &&
                      spatial_map_geo_equal(back, cell),
                  "geo centre re-locates itself");
            CHECK(spatial_map_geo_angular_radius(cell, &radius) ==
                      SPATIAL_OK &&
                  spatial_map_angular_distance(center, dir, &cdist) ==
                      SPATIAL_OK &&
                  cdist <= radius + 1e-9,
                  "geo radius bounds contained direction");
            if (radius > worst_radius) worst_radius = radius;
            if (level > 0) {
                SpatialGeoCell parent, anc;
                CHECK(spatial_map_geo_parent(cell, &parent) == SPATIAL_OK &&
                          spatial_map_geo_is_ancestor(parent, cell),
                      "geo parent is ancestor");
                CHECK(spatial_map_geo_ancestor(cell, 0, &anc) ==
                              SPATIAL_OK &&
                          anc.face == cell.face && anc.path == 0,
                      "geo level0 ancestor is face");
                SpatialGeoCell coarse;
                CHECK(spatial_map_geo_locate(dir, level - 1, &coarse) ==
                              SPATIAL_OK &&
                          spatial_map_geo_equal(coarse, parent),
                      "geo locate refines consistently");
            }
            uint64_t key = 0;
            SpatialGeoCell decoded;
            CHECK(spatial_map_geo_encode(cell, &key) == SPATIAL_OK &&
                      spatial_map_geo_decode(key, &decoded) == SPATIAL_OK &&
                      spatial_map_geo_equal(decoded, cell),
                  "geo encode/decode round-trip");
        }
        CHECK(worst_radius < prev_radius, "geo radius shrinks per level");
        if (level > 0)
            CHECK(worst_radius < 0.65 * prev_radius,
                  "geo radius roughly halves per level");
        prev_radius = worst_radius;
    }

    /* Area tiling: all cells at level 2 sum to 4*pi; children sum
     * to parent area. */
    {
        double total = 0.0;
        for (int gface = 0; gface < SPATIAL_ICO_FACES; gface++)
            for (uint32_t path = 0; path < 16; path++) {
                SpatialGeoCell cell = {(uint8_t)gface, 2, path};
                double area = 0.0;
                CHECK(spatial_map_geo_area(cell, &area) == SPATIAL_OK &&
                          area > 0.0,
                      "geo area positive");
                total += area;
            }
        CHECK(near(total, 4.0 * acos(-1.0), 1e-9),
              "geo level2 areas tile sphere");
        SpatialGeoCell parent = {3, 1, 2};
        double parea = 0.0, csum = 0.0;
        CHECK(spatial_map_geo_area(parent, &parea) == SPATIAL_OK,
              "geo parent area");
        for (int child = 0; child < 4; child++) {
            SpatialGeoCell gchild;
            double area = 0.0;
            CHECK(spatial_map_geo_child(parent, child, &gchild) == SPATIAL_OK &&
                      spatial_map_geo_area(gchild, &area) == SPATIAL_OK,
                  "geo child area");
            csum += area;
        }
        CHECK(near(csum, parea, 1e-12), "geo children tile parent");
    }

    /* Neighbours exhaustive to level 3: distinct, same level,
     * shares exactly the two edge corners, and crossing back over
     * the shared edge returns the original cell. */
    for (int level = 0; level <= 3; level++) {
        uint32_t paths = 1u << (2 * level);
        for (int gface = 0; gface < SPATIAL_ICO_FACES; gface++)
            for (uint32_t path = 0; path < paths; path++) {
                SpatialGeoCell cell = {(uint8_t)gface, (uint8_t)level, path};
                double corners[3][3];
                CHECK(spatial_map_geo_corners(cell, corners) == SPATIAL_OK,
                      "geo corners ok");
                for (int edge = 0; edge < 3; edge++) {
                    SpatialGeoCell nb;
                    CHECK(spatial_map_geo_neighbor(cell, edge, &nb) ==
                              SPATIAL_OK,
                          "geo neighbour ok");
                    CHECK(nb.level == level &&
                              !spatial_map_geo_equal(nb, cell),
                          "geo neighbour distinct same level");
                    double nc[3][3];
                    CHECK(spatial_map_geo_corners(nb, nc) == SPATIAL_OK,
                          "geo neighbour corners ok");
                    int shared = 0;
                    for (int i = 0; i < 3; i++)
                        for (int j = 0; j < 3; j++) {
                            double d = 0.0;
                            spatial_map_angular_distance(corners[i], nc[j],
                                                         &d);
                            if (d < 1e-9) shared++;
                        }
                    CHECK(shared == 2, "geo neighbour shares edge corners");
                    bool returns = false;
                    for (int e2 = 0; e2 < 3; e2++) {
                        SpatialGeoCell back;
                        if (spatial_map_geo_neighbor(nb, e2, &back) ==
                                SPATIAL_OK &&
                            spatial_map_geo_equal(back, cell))
                            returns = true;
                    }
                    CHECK(returns, "geo neighbour crossing is reversible");
                }
            }
    }

    /* Fail-closed: invalid cells/directions leave outputs untouched. */
    {
        SpatialGeoCell bad = {20, 0, 0}, sentinel = {1, 2, 3}, out_cell = sentinel;
        double corners[3][3] = {{-9, -9, -9}, {-9, -9, -9}, {-9, -9, -9}};
        CHECK(spatial_map_geo_corners(bad, corners) == SPATIAL_ERR_INVALID &&
                  corners[0][0] == -9,
              "geo bad face rejected untouched");
        SpatialGeoCell badpath = {0, 1, 4};
        CHECK(spatial_map_geo_parent(badpath, &out_cell) ==
                      SPATIAL_ERR_INVALID &&
                  spatial_map_geo_equal(out_cell, sentinel),
              "geo path out of range rejected untouched");
        SpatialGeoCell root = {0, 0, 0};
        CHECK(spatial_map_geo_parent(root, &out_cell) ==
              SPATIAL_ERR_INVALID,
              "geo root has no parent");
        SpatialGeoCell deepest = {0, SPATIAL_GEO_MAX_LEVEL, 0};
        CHECK(spatial_map_geo_child(deepest, 0, &out_cell) ==
              SPATIAL_ERR_INVALID,
              "geo deepest has no child");
        CHECK(spatial_map_geo_child(root, 4, &out_cell) ==
              SPATIAL_ERR_INVALID,
              "geo child index rejected");
        CHECK(spatial_map_geo_neighbor(root, 3, &out_cell) ==
              SPATIAL_ERR_INVALID,
              "geo edge index rejected");
        const double zero_dir[3] = {0, 0, 0};
        CHECK(spatial_map_geo_locate(zero_dir, 2, &out_cell) ==
                  SPATIAL_ERR_INVALID &&
                  spatial_map_geo_equal(out_cell, sentinel),
              "geo zero direction rejected untouched");
        uint64_t badkey = (uint64_t)20 << 24; /* face 20 */
        CHECK(spatial_map_geo_decode(badkey, &out_cell) ==
              SPATIAL_ERR_INVALID,
              "geo decode bad face rejected");
        CHECK(!spatial_map_geo_is_ancestor(bad, root),
              "geo invalid ancestor false");
    }

    if (failures) {
        printf("test_spatial_map: %d FAILURES\n", failures);
        return 1;
    }
    printf("test_spatial_map: OK\n");
    return 0;
}
