# Spatial mapping

Slice 1 of the two spatial research products (regular 3D grid;
tetrahedral/spherical/triangular), implemented in `spatial_map.c/.h`
beside `node_bus`/`platonic`. Not a registered module; explicit
one-shot production caller below; distinct from the stock `spatial` landmark module.

## What is implemented

- **Regular grid substrate**: integer `(x,y,z)` cells (21 bits/axis
  with bias), floor-division quantization (negatives floor, never
  truncate), Morton (Z-order) keys, sparse Morton-sorted store
  (1024 cells), log-odds occupancy evidence clamped to ±5.00 with
  occupied/free/unknown kept distinct — unknown is not free, and weak
  evidence below threshold stays unknown. Exact neighbour counts
  (declared 6- or 26-connectivity), exact box queries with truncation
  reported, deterministic FNV-1a digest independent of insertion order.
- **Barycentric layer**: triangle and tetrahedron weights (sum to 1,
  negative tet lambda names the crossed face), mean-ratio tet quality
  in (0,1] so slivers can be gated by the caller.
- **Spherical layer**: direction → icosahedral face id (level 0),
  face centres, symmetric edge-neighbour faces, slerp with antipodal
  rejection, angular distance. Directions are unit vectors, never
  lat/long, so there is no pole/seam singularity.
- **Geodesic refinement** (lane AT): each face subdivides into four
  spherical triangles per level (edge midpoints reprojected to the
  sphere), levels 0–12, `20 * 4^level` cells. A cell is
  `(face, level, path)` with one base-4 child digit per level
  (0/1/2 corner children, 3 central), so parent/child/ancestor are
  path shifts and descendants form a contiguous path range.
  Direction → containing cell with deterministic boundary ties,
  closed-triangle containment, corners/centre, angular radius
  (bounds every contained direction, roughly halving per level),
  spherical-excess area (one level tiles the sphere: areas sum to
  4π, children sum to parent), edge neighbours across face
  boundaries (shared-edge crossing is reversible), and a packed
  64-bit key. Verified exhaustively for neighbours to level 3 and
  by seeded directions to level 6.
- **Hex layer**: axial coordinates, exact distance, 6 neighbours,
  60° rotation with group laws test-pinned.

Everything fails closed: out-of-range cells, degenerate simplices,
non-finite input, payload conflicts, and antipodal slerp are rejected
with outputs/state untouched.

## Honest limits

No sensor/device caller or persistence yet; no octree/LOD pruning (flat sparse store), no
Hilbert ordering, no ESDF, no mesh generation or point-location walk,
payload is an id not a pointer. Geodesic cells are addressing/geometry
only: no occupancy evidence is stored per geodesic cell yet, and
neighbour lookup locates a probe point rather than walking a mesh.
Cartesian remains the substrate; the barycentric /
spherical / hex layer converts at this one boundary.

## Sequencing

Slice 1 store+queries → io observation landing in cells → cognition
spatial consult → module placement → assembly/percolation probes;
spatial facts as face/cell ids in the knowledge base.


## Production caller

`agi spatial observe <x> <y> <z> <log_odds_q>` records explicit
caller-supplied cell evidence in a process-lifetime grid, and
`agi spatial query <x> <y> <z>` reports occupied/free or abstains when
the cell is unknown. Unknown is never reported as free. No sensor or
device observation is invented, and the grid is not persisted across
invocations in this slice.
