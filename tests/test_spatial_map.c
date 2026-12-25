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

    if (failures) {
        printf("test_spatial_map: %d FAILURES\n", failures);
        return 1;
    }
    printf("test_spatial_map: OK\n");
    return 0;
}
