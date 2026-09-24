#pragma once

#include "math/math.h"

#include <cassert>
#include <cstdint>
#include <vector>

namespace SAT {

// NOTES:
// https://research.ncl.ac.uk/game/mastersdegree/gametechnologies/previousinformation/physics4collisiondetection/2017%20Tutorial%204%20-%20Collision%20Detection.pdf
//
//
// 1. Simulate motion of bodies in the world
// 2. Determine if it is possible for two objects to have collided or
//    intersected (Broad Phase)
// 3. Detect when two bodies have collided or intersected and extract
//    information about those collisions (Narrow Phase)
// 4. Compute a resolution to any intersections
//
// - Different pairs of collision types need their own algorithms
// - Checking every object against every other object is too expensive to
// compute
// - Code needs to be structured so that we only check collisions for pairs that
// are likely to have collided (this is the Broad Phase filter, where Narrow
// Phase is the actual collision check computation)
// - In general, this separation of Broad Phase and Narrow Phase is simply for
// optimization, since we could check every collider against every collider
// if N is small (only implement Narrow Phase)
// - One Broad Phase technique could be a sphear to sphear check or a bounding
// box check, or a capsule check between all object pairs (depending on
// situation)
// - Checking every object against every object in Broad Phase is still N^2,
// which needs to be reduced by grouping nearby objects
//
// - The Broad Phase grouping can be done by partitioning the world into smaller
// spaces (for example using BSP-Trees, AKA acceleration strucutures)
// - Objects can be in multiple world partitions at the same time
//
// - Another step is to sort and sweep the projected bounding boxes along each
// axis to discard impossible interesction pairs:
// 1. Per axis, construct a list of bounding box boundary points (points that
//    reference a collider)
// 2. Sort the list
// 5. Traverse the list (also allocate an active list for pair checking):
//      -> When a start position of a collider is found
//          -> Add the collider to active list
//          -> Any existing colliders in the active list are potential
//          collisions with this collider
//      -> When an end position of a collider is found
//          -> Remove from active list
//
// - Narrow phase usually consists of polygonal collision checks
//
// - Each object needs collision data for Broad Phase and Narrow Phase checks,
// bounding box shapes or sphere size etc.
//
// - To resolve collisions, we need to collect data about the collision
// - Simple collision can do with penetration depth, collision surface normal,
// but complex collisions need more (Manifolds or something?)
//
// - Complex collision shapes can be convex or concave
// - Any concave shape can be split into multiple convex shapes
// - SAT only works with convex shapes
// - SAT states that two objects are not colliding if a line can be drawn
// between them so that the line does not intersect the objects
// - This line check can be done by projecting the two polygonal shapes along
// each face normal's axis for both shapes
// - This can be optimized by exiting early when we have found a single case
// where a separating axis has been identified
// - Parallel axes don't need to be checked multiple times, for example two
// shapes that have the same rotation only need one shape's worth of checks
//
// - 3D SAT requires checking for plane instead of line and additional axes
// using edges
//
// - Spheres however have infinite normals
// - BUT if all shapes are convex, there will ever only be a single point of
// collision contact, which means we only need to find a single axis
// - Between a sphere and a sphere that axis is the direction to the center
// points, but between a sphere and polyhedron, its the center points and the
// center point to the closest point on the polyhedron
//
//
// - For 2D you should only sweep on one axis and detect the AABB collision by
// directly checking the generated pairs, without a second sweep!

struct Collider {
  uint32_t index = 0xFFFFFFFFu;
  uint32_t generation = 0;

  bool valid() const { return index != 0xFFFFFFFFu; }
};

struct CollisionSystem2D {
  static constexpr uint32_t INVALID_INDEX = 0xFFFFFFFFu;
  static constexpr uint32_t MAX_COLLIDERS = 1024;
  static constexpr uint32_t MAX_VERTICES_PER_CONVEX = 1024;

  // For narrow phase SAT
  static constexpr uint32_t MAX_TEMP_UNIQUE_EDGES = MAX_VERTICES_PER_CONVEX / 2;

  struct Edge {
    math::vec2 a;
    math::vec2 b;
  };

  struct CircleCollider {
    float radius;
  };

  struct QuadCollider {
    math::vec2 half_extents;
  };

  struct ConvexShapeCollider {
    std::array<math::vec2, CollisionSystem2D::MAX_VERTICES_PER_CONVEX>
        vertices; // local space, CCW, must be convex, with N >= 3
    uint32_t num_vertices = 0;
  };

  struct BoundingBox {
    math::vec2 a;
    math::vec2 b;
  };

  struct ColliderPair {
    uint32_t a, b;
  };

  struct BBoxAxisEndPoint {
    uint32_t collider_idx;
    float point;
    bool is_starting_point; // object is removed from active list when this is
                            // false
  };

  enum Type {
    None,
    Circle,
    Quad,
    Convex,
  };

  // Dense contiguous storage. Valid range: [0, num_colliders).
  std::array<math::vec2, MAX_COLLIDERS> positions = {};
  std::array<float, MAX_COLLIDERS> rotations = {}; // radians
  std::array<float, MAX_COLLIDERS> scales = {};    // radians
  std::array<CircleCollider, MAX_COLLIDERS> circles = {};
  std::array<QuadCollider, MAX_COLLIDERS> quads = {};
  std::array<ConvexShapeCollider, MAX_COLLIDERS> convex_shapes = {};
  std::array<Type, MAX_COLLIDERS> types = {};
  uint32_t num_colliders = 0;

  // Stable/sparse side.
  struct Slot {
    uint32_t dense_idx = INVALID_INDEX;
    uint32_t generation = 0;
    uint32_t next_free = INVALID_INDEX;
  };

  std::array<Slot, MAX_COLLIDERS> slots;
  std::array<uint32_t, MAX_COLLIDERS> dense_to_slot;
  uint32_t free_head = INVALID_INDEX;

  CollisionSystem2D() {
    for (uint32_t i = 0; i < MAX_COLLIDERS; ++i) {
      slots[i].next_free = (i + 1 < MAX_COLLIDERS) ? i + 1 : INVALID_INDEX;
    }
    free_head = MAX_COLLIDERS ? 0 : INVALID_INDEX;
  }

  uint32_t alloc_slot() {
    assert(free_head != INVALID_INDEX);
    if (free_head == INVALID_INDEX)
      return INVALID_INDEX;

    uint32_t s = free_head;
    free_head = slots[s].next_free;
    return s;
  }

  void release_slot(uint32_t s) {
    slots[s].next_free = free_head;
    free_head = s;
  }

  bool is_alive(Collider h) const {
    return h.index < MAX_COLLIDERS &&
           slots[h.index].generation == h.generation &&
           slots[h.index].dense_idx != INVALID_INDEX;
  }

  uint32_t dense_index(Collider h) const { return slots[h.index].dense_idx; }

  struct Frame {

    struct BroadPhase {
      std::array<BoundingBox, MAX_COLLIDERS> bboxes = {}; // world space

      // Sort and Sweep
      std::array<BBoxAxisEndPoint, 2 * MAX_COLLIDERS> bbox_end_points = {};
      uint32_t num_end_points;

      // starting end points
      std::array<BBoxAxisEndPoint *, MAX_COLLIDERS> active_list = {};
      uint32_t num_active;

      std::array<ColliderPair, MAX_COLLIDERS * MAX_COLLIDERS> sweep_collisions =
          {};
      uint32_t num_sweep_collisions;

      std::array<ColliderPair, MAX_COLLIDERS * MAX_COLLIDERS> broad_collisions =
          {};
      uint32_t num_broad_collisions;

    } broad_phase;

    struct NarrowPhase {
      std::array<ColliderPair, MAX_COLLIDERS * MAX_COLLIDERS>
          narrow_collisions = {};
      uint32_t num_narrow_collisions;

      std::array<Edge, MAX_TEMP_UNIQUE_EDGES> temp_unique_edges = {};

    } narrow_phase;

  } frame;
};

std::vector<math::vec2> get_triangle_verts(float radius = 1.0f);

Collider create_collider_circle_2d(CollisionSystem2D *system,
                                   float radius = 1.0f,
                                   math::vec2 pos = {0.0f, 0.0f},
                                   float angle_rad = 0.0f, float scale = 1.0f);
Collider create_collider_quad_2d(CollisionSystem2D *system,
                                 math::vec2 half_extents = {1.0f, 1.0f},
                                 math::vec2 pos = {0.0f, 0.0f},
                                 float angle_rad = 0.0f, float scale = 1.0f);
Collider create_collider_convex_2d(CollisionSystem2D *system,
                                   const std::vector<math::vec2> &vertices,
                                   math::vec2 pos = {0.0f, 0.0f},
                                   float angle_rad = 0.0f, float scale = 1.0f);
void destroy_collider(CollisionSystem2D *system, Collider handle);

void set_position(CollisionSystem2D *system, Collider handle,
                  math::vec2 new_pos);
void move(CollisionSystem2D *system, Collider handle, math::vec2 delta_pos);

void set_rotation(CollisionSystem2D *system, Collider handle, float angle_rad);
void rotate(CollisionSystem2D *system, Collider handle, float angle_rad_delta);

void set_scale(CollisionSystem2D *system, Collider handle, float scale);
void scale(CollisionSystem2D *system, Collider handle, float scale_delta);

math::vec2 local_to_world(math::vec2 position, float angle_rad, float scale,
                          math::vec2 local_point);

math::vec2 world_to_local(math::vec2 position, float angle_rad, float scale,
                          math::vec2 world_point);

void detect_collisions(CollisionSystem2D *system);

} // namespace SAT
