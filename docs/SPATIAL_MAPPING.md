# Spatial mapping

Slice 1 of the two spatial research products (regular 3D grid;
tetrahedral/spherical/triangular), implemented in `spatial_map.c/.h`
beside `node_bus`/`platonic`. Not a registered module, no production
caller yet; distinct from the stock `spatial` landmark module.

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
- **Hex layer**: axial coordinates, exact distance, 6 neighbours,
  60° rotation with group laws test-pinned.

Everything fails closed: out-of-range cells, degenerate simplices,
non-finite input, payload conflicts, and antipodal slerp are rejected
with outputs/state untouched.

## Honest limits

No production caller; no octree/LOD pruning (flat sparse store), no
Hilbert ordering, no ESDF, no mesh generation or point-location walk,
no geodesic refinement below icosahedral face level, payload is an id
not a pointer. Cartesian remains the substrate; the barycentric /
spherical / hex layer converts at this one boundary.

## Sequencing

Slice 1 store+queries → io observation landing in cells → cognition
spatial consult → module placement → assembly/percolation probes;
spatial facts as face/cell ids in the knowledge base.
