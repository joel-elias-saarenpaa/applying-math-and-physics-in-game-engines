#include "sat/sat.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace SAT {

static const float PI = std::numbers::pi_v<float>;
static const float TWO_PI_3 = 2.0f * PI / 3.0f;

std::vector<math::vec2> get_triangle_verts(float radius) {
  std::vector<math::vec2> convex_verts;
  convex_verts.reserve(3);

  for (int i = 0; i < 3; ++i) {
    const float a = PI * 0.5f + i * TWO_PI_3;
    convex_verts.push_back({radius * std::cos(a), radius * std::sin(a)});
  }
  return convex_verts;
}

static Collider create_collider_slot(CollisionSystem2D *system,
                                     CollisionSystem2D::Type type) {
  assert(system);
  assert(type != CollisionSystem2D::Type::None);

  uint32_t slot = system->alloc_slot();
  assert(slot != CollisionSystem2D::INVALID_INDEX);
  if (slot == CollisionSystem2D::INVALID_INDEX)
    return {};

  assert(system->num_colliders < CollisionSystem2D::MAX_COLLIDERS);
  if (system->num_colliders >= CollisionSystem2D::MAX_COLLIDERS) {
    return {};
  }

  uint32_t dense_idx = system->num_colliders++;

  system->slots[slot].dense_idx = dense_idx;
  system->dense_to_slot[dense_idx] = slot;
  system->types[dense_idx] = type;

  return Collider{slot, system->slots[slot].generation};
}

Collider create_collider_circle_2d(CollisionSystem2D *system, float radius,
                                   math::vec2 pos, float angle_rad,
                                   float scale) {
  assert(system);
  assert(radius > 0.0f);

  Collider h = create_collider_slot(system, CollisionSystem2D::Type::Circle);
  assert(h.valid());
  if (!h.valid())
    return h;

  const uint32_t d = system->slots[h.index].dense_idx;

  system->positions[d] = pos;
  system->rotations[d] = angle_rad;
  system->scales[d] = scale;
  system->circles[d].radius = radius;

  return h;
}

Collider create_collider_quad_2d(CollisionSystem2D *system,
                                 math::vec2 half_extents, math::vec2 pos,
                                 float angle_rad, float scale) {
  assert(system);
  assert(half_extents[0] > 0);
  assert(half_extents[1] > 0);

  Collider h = create_collider_slot(system, CollisionSystem2D::Type::Quad);
  assert(h.valid());
  if (!h.valid())
    return h;

  const uint32_t d = system->slots[h.index].dense_idx;

  system->positions[d] = pos;
  system->rotations[d] = angle_rad;
  system->scales[d] = scale;
  system->quads[d].half_extents = half_extents;

  return h;
}

Collider
create_collider_convex_2d(CollisionSystem2D *system,
                          const std::vector<math::vec2> &local_vertices,
                          math::vec2 pos, float angle_rad, float scale) {
  assert(system);
  assert(!local_vertices.empty());
  assert(local_vertices.size() >= 3);
  assert(local_vertices.size() <= CollisionSystem2D::MAX_VERTICES_PER_CONVEX);

  Collider h = create_collider_slot(system, CollisionSystem2D::Type::Convex);
  assert(h.valid());
  if (!h.valid())
    return h;

  const uint32_t d = system->slots[h.index].dense_idx;

  system->positions[d] = pos;
  system->rotations[d] = angle_rad;
  system->scales[d] = scale;

  CollisionSystem2D::ConvexShapeCollider *shape = &system->convex_shapes[d];
  const size_t n = std::min(local_vertices.size(), shape->vertices.size());
  std::copy_n(local_vertices.begin(), n, shape->vertices.begin());

  shape->num_vertices = n;

  return h;
}

void destroy_collider(CollisionSystem2D *system, Collider handle) {
  assert(system);
  assert(system->is_alive(handle));
  if (!system->is_alive(handle))
    return;

  const uint32_t slot = handle.index;
  const uint32_t dense = system->slots[slot].dense_idx;
  const uint32_t last = --system->num_colliders;

  if (dense != last) {
    const CollisionSystem2D::Type last_type = system->types[last];

    // Move last dense element into the hole.
    system->positions[dense] = system->positions[last];
    system->rotations[dense] = system->rotations[last];
    system->scales[dense] = system->scales[last];
    system->types[dense] = last_type;

    switch (last_type) {
    case CollisionSystem2D::Type::Circle:
      system->circles[dense] = system->circles[last];
      break;
    case CollisionSystem2D::Type::Quad:
      system->quads[dense] = system->quads[last];
      break;
    case CollisionSystem2D::Type::Convex:
      system->convex_shapes[dense] = system->convex_shapes[last];
      break;
    default:
      break;
    }

    // Fix the moved element's stable handle -> dense mapping.
    const uint32_t moved_slot = system->dense_to_slot[last];
    system->slots[moved_slot].dense_idx = dense;
    system->dense_to_slot[dense] = moved_slot;
  }

  // Invalidate destroyed handle.
  system->slots[slot].dense_idx = CollisionSystem2D::INVALID_INDEX;
  system->slots[slot].generation++;
  system->release_slot(slot);
}

void set_position(CollisionSystem2D *system, Collider handle,
                  math::vec2 new_pos) {
  const uint32_t d = system->slots[handle.index].dense_idx;
  system->positions[d] = new_pos;
}

void move(CollisionSystem2D *system, Collider handle, math::vec2 delta_pos) {
  const uint32_t d = system->slots[handle.index].dense_idx;
  system->positions[d] += delta_pos;
}

void set_rotation(CollisionSystem2D *system, Collider handle, float angle_rad) {
  const uint32_t d = system->slots[handle.index].dense_idx;
  system->rotations[d] = angle_rad;
}

void rotate(CollisionSystem2D *system, Collider handle, float angle_rad_delta) {
  const uint32_t d = system->slots[handle.index].dense_idx;
  system->rotations[d] += angle_rad_delta;
}

void set_scale(CollisionSystem2D *system, Collider handle, float scale) {
  const uint32_t d = system->slots[handle.index].dense_idx;
  system->scales[d] = scale;
}

void scale(CollisionSystem2D *system, Collider handle, float scale_delta) {
  const uint32_t d = system->slots[handle.index].dense_idx;
  system->scales[d] += scale_delta;
}

math::vec2 local_to_world(math::vec2 position, float angle_rad, float scale,
                          math::vec2 local_point) {
  const float c = std::cos(angle_rad);
  const float s = std::sin(angle_rad);

  const float sx = scale * local_point[0];
  const float sy = scale * local_point[1];

  return {position[0] + c * sx - s * sy, position[1] + s * sx + c * sy};
}

math::vec2 world_to_local(math::vec2 position, float angle_rad, float scale,
                          math::vec2 world_point) {
  const float c = std::cos(angle_rad);
  const float s = std::sin(angle_rad);
  const math::vec2 d = world_point - position;

  // R^T · d, then divide by scale
  const float inv_scale = 1.0f / scale;
  return {(c * d[0] + s * d[1]) * inv_scale,
          (-s * d[0] + c * d[1]) * inv_scale};
}

static CollisionSystem2D::BoundingBox
compute_bbox_circle(math::vec2 pos, float scale, float radius) {
  const float r = radius * scale;

  CollisionSystem2D::BoundingBox bb;
  bb.a = math::vec(pos[0] - r, pos[1] - r);
  bb.b = math::vec(pos[0] + r, pos[1] + r);
  return bb;
}

static CollisionSystem2D::BoundingBox
compute_bbox_quad(math::vec2 pos, float angle_rad, float scale,
                  math::vec2 half_extents) {
  const float hx = half_extents[0];
  const float hy = half_extents[1];

  const math::vec2 corners[4] = {
      local_to_world(pos, angle_rad, scale, math::vec2{-hx, -hy}),
      local_to_world(pos, angle_rad, scale, math::vec2{+hx, -hy}),
      local_to_world(pos, angle_rad, scale, math::vec2{+hx, +hy}),
      local_to_world(pos, angle_rad, scale, math::vec2{-hx, +hy}),
  };

  CollisionSystem2D::BoundingBox bb;
  bb.a = bb.b = corners[0];
  for (int k = 1; k < 4; ++k) {
    if (corners[k][0] < bb.a[0])
      bb.a[0] = corners[k][0];
    if (corners[k][1] < bb.a[1])
      bb.a[1] = corners[k][1];
    if (corners[k][0] > bb.b[0])
      bb.b[0] = corners[k][0];
    if (corners[k][1] > bb.b[1])
      bb.b[1] = corners[k][1];
  }
  return bb;
}
static CollisionSystem2D::BoundingBox compute_bbox_convex(
    math::vec2 pos, float angle_rad, float scale,
    const std::array<math::vec2, CollisionSystem2D::MAX_VERTICES_PER_CONVEX>
        &local_vertices) {
  CollisionSystem2D::BoundingBox bb;
  bb.a = math::vec(std::numeric_limits<float>::infinity(),
                   std::numeric_limits<float>::infinity());
  bb.b = math::vec(-std::numeric_limits<float>::infinity(),
                   -std::numeric_limits<float>::infinity());

  for (const math::vec2 &v : local_vertices) {
    const math::vec2 w = local_to_world(pos, angle_rad, scale, v);

    if (w[0] < bb.a[0])
      bb.a[0] = w[0];
    if (w[1] < bb.a[1])
      bb.a[1] = w[1];
    if (w[0] > bb.b[0])
      bb.b[0] = w[0];
    if (w[1] > bb.b[1])
      bb.b[1] = w[1];
  }

  return bb;
}

static void prepare_frame(CollisionSystem2D *system) {
  CollisionSystem2D::Frame::BroadPhase *broad = &system->frame.broad_phase;
  broad->num_end_points = 0;
  broad->num_active = 0;
  broad->num_sweep_collisions = 0;
  broad->num_broad_collisions = 0;

  CollisionSystem2D::Frame::NarrowPhase *narrow = &system->frame.narrow_phase;
  narrow->num_narrow_collisions = 0;
}

static void compute_world_space_bboxes(CollisionSystem2D *system) {
  CollisionSystem2D::Frame::BroadPhase *broad = &system->frame.broad_phase;

  for (uint32_t i = 0; i < system->num_colliders; ++i) {
    const math::vec2 pos = system->positions[i];
    const float angle_rad = system->rotations[i];
    const float scale = system->scales[i];

    switch (system->types[i]) {
    case CollisionSystem2D::Type::Circle: {
      const CollisionSystem2D::CircleCollider &circle = system->circles[i];
      broad->bboxes[i] = compute_bbox_circle(pos, scale, circle.radius);
      break;
    }
    case CollisionSystem2D::Type::Quad: {
      const CollisionSystem2D::QuadCollider &quad = system->quads[i];
      broad->bboxes[i] =
          compute_bbox_quad(pos, angle_rad, scale, quad.half_extents);
      break;
    }
    case CollisionSystem2D::Type::Convex: {
      const CollisionSystem2D::ConvexShapeCollider &shape =
          system->convex_shapes[i];
      broad->bboxes[i] =
          compute_bbox_convex(pos, angle_rad, scale, shape.vertices);
      break;
    }
    case CollisionSystem2D::Type::None:
      broad->bboxes[i] = {};
      break;
    }
  }
}

static void sort_and_sweep_x_axis(CollisionSystem2D *system) {
  CollisionSystem2D::Frame::BroadPhase *broad = &system->frame.broad_phase;

  // Sort and sweep on x-axis
  for (uint32_t i = 0; i < system->num_colliders; ++i) {
    // broad->axis_end_points size == 2 * system->num_colliders, so this is
    // safe
    uint32_t x_idx = 0;
    broad->bbox_end_points[broad->num_end_points++] =
        CollisionSystem2D::BBoxAxisEndPoint{
            .collider_idx = i,
            .point = broad->bboxes[i].a[x_idx],
            .is_starting_point = true,
        };
    broad->bbox_end_points[broad->num_end_points++] =
        CollisionSystem2D::BBoxAxisEndPoint{
            .collider_idx = i,
            .point = broad->bboxes[i].b[x_idx],
            .is_starting_point = false,
        };
  }

  // Sort bbox endpoints (small to big)
  std::sort(broad->bbox_end_points.begin(),
            broad->bbox_end_points.begin() + broad->num_end_points,
            [](const CollisionSystem2D::BBoxAxisEndPoint &a,
               const CollisionSystem2D::BBoxAxisEndPoint &b) {
              if (a.point != b.point)
                return a.point < b.point;

              // At the same coordinate, starts must come before ends
              if (a.is_starting_point != b.is_starting_point)
                return a.is_starting_point;

              return a.collider_idx < b.collider_idx;
            });

  // Traverse the sorted end points, and create possible collider pairs
  for (uint32_t i = 0; i < broad->num_end_points; ++i) {
    // The idea is that we keep track of starting positions of each bbox end
    // point in our sorted bbox end point list
    //
    // Every time we find a start point, we mark the collider as active
    //
    // Then when we find its end point, we mark it as inactive
    //
    // When a collider is active, any new point we find until we hit the end
    // point of an active collider, is a possible collision
    //
    // Originally, the end points are random, since the bboxes are constructed
    // from memory, not ordered by world space position:
    // b0__________c0__________a1_____....
    //
    //
    // So we sort by world space position axis:
    // a0__________b0__________b1_____c0__a1_______c1
    // |__________________________________|
    //                  |
    //     a can collide with b and c
    //
    // a0_____...
    // |
    // Mark collider as active
    //
    // a0__________b0_______...
    //             |
    //             Since collider a is active, point b0 (of collider b) must
    //             be before the end point of collider a (point a1)
    //
    // ...___b1_____c0__a1_____
    //                  |
    //                  The end point of collider a has been found, we must
    //                  remove it from active colliders, since all possible
    //                  collisions with collider a have now been recorded!

    CollisionSystem2D::BBoxAxisEndPoint *end_point = &broad->bbox_end_points[i];

    // Add or remove active collider
    if (broad->bbox_end_points[i].is_starting_point) {

      // All previous active end points are possible collisions, when the
      // bbox_end_points is sorted
      for (uint32_t j = 0; j < broad->num_active; ++j) {
        broad->sweep_collisions[broad->num_sweep_collisions++] =
            CollisionSystem2D::ColliderPair{
                .a = end_point->collider_idx,            // current sorted
                .b = broad->active_list[j]->collider_idx // from active list
            };
      }

      // is starting point,start recording possible collisions
      broad->active_list[broad->num_active++] = end_point;

    } else {
      // is end point, all collisions have been recorded

      // Find corresponding active starting point (that is to be removed) and
      // swap with last to maintain a dense array
      // Then decrement the number of active colliders
      bool found = false;
      for (uint32_t current_idx = 0; current_idx < broad->num_active;
           ++current_idx) {
        CollisionSystem2D::BBoxAxisEndPoint *starting_point =
            broad->active_list[current_idx];
        assert(starting_point->is_starting_point);

        // If found, swap the starting point with the last element and
        // decrease the number of active colliders
        if (starting_point->collider_idx == end_point->collider_idx) {
          const uint32_t last_idx = broad->num_active - 1;

          std::swap(broad->active_list[current_idx],
                    broad->active_list[last_idx]);

          // Remove last element
          broad->num_active--;

          found = true;
          break;
        }
      }
      assert(found);
    }
  }
}

static void test_y_intersect_on_sweep_pairs(CollisionSystem2D *system) {
  CollisionSystem2D::Frame::BroadPhase *broad = &system->frame.broad_phase;

  for (uint32_t i = 0; i < broad->num_sweep_collisions; ++i) {
    CollisionSystem2D::ColliderPair *pair = &broad->sweep_collisions[i];

    CollisionSystem2D::BoundingBox a = broad->bboxes[pair->a];
    CollisionSystem2D::BoundingBox b = broad->bboxes[pair->b];

    float aay = a.a[1];
    float aby = a.b[1];
    float bay = b.a[1];
    float bby = b.b[1];

    const bool y_overlap = (aay <= bby) && (bay <= aby);
    if (y_overlap) {
      broad->broad_collisions[broad->num_broad_collisions++] = *pair;
      // printf("COLLISION!\n");
    }
  }
}

static void broad_phase(CollisionSystem2D *system) {
  compute_world_space_bboxes(system);

  // Populates the x-axis sweep collision list
  sort_and_sweep_x_axis(system);

  // Populates final broad phase collision pair list
  test_y_intersect_on_sweep_pairs(system);
}

static void circle_circle_check(CollisionSystem2D *system, uint32_t a,
                                uint32_t b) {
  CollisionSystem2D::Frame::NarrowPhase *narrow = &system->frame.narrow_phase;

  // Both are circles, do circle collision test
  math::vec2 pos_a = system->positions[a];
  math::vec2 pos_b = system->positions[b];
  float scale_a = system->scales[a];
  float scale_b = system->scales[b];
  float rad_a = system->circles[a].radius;
  float rad_b = system->circles[b].radius;

  // If the distance between the circles is smaller than their combined
  // radius, they must be colliding
  if (math::length(pos_b - pos_a) <= rad_a * scale_a + rad_b * scale_b) {
    // printf("CIRCLE COLLISION!\n");
    narrow->narrow_collisions[narrow->num_narrow_collisions++] = {a, b};
  }
}

static void circle_quad_check(CollisionSystem2D *system, uint32_t circle,
                              uint32_t quad) {
  CollisionSystem2D::Frame::NarrowPhase *narrow = &system->frame.narrow_phase;

  const math::vec2 circle_pos = system->positions[circle];
  const float circle_rad_world =
      system->circles[circle].radius * system->scales[circle];

  const math::vec2 quad_pos = system->positions[quad];
  const float quad_rot = system->rotations[quad];
  const float quad_scale = system->scales[quad];

  // Circle center in the quad's local (unscaled) frame.
  const math::vec2 local =
      world_to_local(quad_pos, quad_rot, quad_scale, circle_pos);

  // Half-extents are already in the quad's local frame.
  const math::vec2 he = system->quads[quad].half_extents;

  // Closest point on the local AABB.
  const math::vec2 closest = {
      std::clamp(local[0], -he[0], he[0]),
      std::clamp(local[1], -he[1], he[1]),
  };

  // Both distance and radius must be in the same (local) frame.
  const math::vec2 diff = local - closest;
  const float local_rad = circle_rad_world / quad_scale;

  if (math::length(diff) <= local_rad) {
    narrow->narrow_collisions[narrow->num_narrow_collisions++] = {circle, quad};
  }
}

// Returns the signed parameter along the axis (origin + t*direction).
// Equivalent to a scalar projection up to a constant scale factor |direction|.
static float project_point_on_axis(const math::vec2 &point,
                                   const math::vec2 &origin,
                                   const math::vec2 &direction) {
  float dd = math::dot(direction, direction);
  return math::dot(point - origin, direction) / dd;
}

static void convex_convex_check(CollisionSystem2D *system, uint32_t a,
                                uint32_t b) {
  CollisionSystem2D::Frame::NarrowPhase *narrow = &system->frame.narrow_phase;

  // Find every unique edge between the shapes
  //
  // For every unique edge, project the shape's vertices to that
  // normal's perpendicular axis
  //
  // Find the min and max vertices on that axis, for both shapes
  //
  // Collision == a_max > b_min || b_min < a_max
  //
  // a_min _____________ b_min _______ a_max ________ b_max
  //                       |             |
  //                       --------------
  //                              |
  //                           Overlap!
  //
  // The algorithm can exit early, if it finds a single axis that doesn't
  // overlap

  const auto &vertices_a = system->convex_shapes[a].vertices;
  const auto &vertices_b = system->convex_shapes[b].vertices;

  const uint32_t num_vertices_a = system->convex_shapes[a].num_vertices;
  const uint32_t num_vertices_b = system->convex_shapes[b].num_vertices;

  const math::vec2 pos_a = system->positions[a];
  const math::vec2 pos_b = system->positions[b];

  const float angle_rad_a = system->rotations[a];
  const float angle_rad_b = system->rotations[b];

  const float scale_a = system->scales[a];
  const float scale_b = system->scales[b];

  assert(num_vertices_a >= 3);
  assert(num_vertices_b >= 3);
  assert(num_vertices_a <= CollisionSystem2D::MAX_VERTICES_PER_CONVEX);
  assert(num_vertices_b <= CollisionSystem2D::MAX_VERTICES_PER_CONVEX);

  // Filter duplicate edges
  auto &unique_wpos_edges = narrow->temp_unique_edges;
  uint32_t num_unique_edges = 0;

  auto is_same_dir = [&](const math::vec2 &e0, const math::vec2 &e1) {
    // ULP (Unit in Last Place) = smallest float step near a value
    // Near 1.0, one ULP is about FLT_EPSILON (~1.19e-7)
    // But after normalize + dot, error is often several ULPs
    // So FLT_EPSILON is too tight
    // 1e-6 is about 8 ULPs

    // Check squared length before normalizing
    // If the edge is zero or tiny, its direction is meaningless
    const float len2_0 = math::dot(e0, e0);
    const float len2_1 = math::dot(e1, e1);
    if (len2_0 <= 1e-24f || len2_1 <= 1e-24f)
      return false;

    const math::vec2 n0 = e0 * (1.0f / std::sqrt(len2_0));
    const math::vec2 n1 = e1 * (1.0f / std::sqrt(len2_1));

    // For unit vectors, dot = cos(angle)
    //
    // Using abs() because n and -n are the same SAT axis
    //
    // After several operations float operations like subtract, normalize, dot
    // product, etc. the values are of by several ULPs
    //
    // For two analytically perfect parallel edges, the dot product is 1.0
    // But for float values, it might be: 0.9999998, 0.9999995
    // So becuause these operations like normalization and dot products produce
    // more error than FLT_EPSILON, we need to have a bigger error tolerance
    //
    // FLT_EPSILON is about 0.028 degrees
    // 1e-6f is about 0.08 degrees, which seems to be a good default
    return std::fabs(math::dot(n0, n1)) >= 1.0f - 1e-6f;
  };

  auto filter_duplicates = [&](const auto &vertices, uint32_t num_vertices,
                               math::vec2 position, float angle_rad,
                               float scale) {
    for (uint32_t i = 0; i < num_vertices; ++i) {
      math::vec2 wpos_edge_a =
          local_to_world(position, angle_rad, scale, vertices[i]);
      math::vec2 wpos_edge_b = local_to_world(position, angle_rad, scale,
                                              vertices[(i + 1) % num_vertices]);
      math::vec2 edge_dir = wpos_edge_b - wpos_edge_a;

      bool skip = false;
      for (uint32_t n = 0; n < num_unique_edges; ++n) {
        math::vec2 stored_dir = unique_wpos_edges[n].b - unique_wpos_edges[n].a;

        // If there exists an edge that has the same direction
        // for SAT calculation, we can skip it
        if (is_same_dir(edge_dir, stored_dir)) {
          skip = true;
          break;
        }
      }

      if (skip)
        continue;

      assert(num_unique_edges + 1 <= CollisionSystem2D::MAX_TEMP_UNIQUE_EDGES);
      unique_wpos_edges[num_unique_edges++] = {wpos_edge_a, wpos_edge_b};
    }
  };

  filter_duplicates(vertices_a, num_vertices_a, pos_a, angle_rad_a, scale_a);
  filter_duplicates(vertices_b, num_vertices_b, pos_b, angle_rad_b, scale_b);

  // Iterate over unique edges and project vertices on the edge normals
  bool found_separating_axis = false;
  for (uint32_t i = 0; i < num_unique_edges; ++i) {
    const CollisionSystem2D::Edge &wpos_edge = unique_wpos_edges[i];
    const math::vec2 wpos_edge_dir = wpos_edge.b - wpos_edge.a;
    const math::vec2 wpos_edge_normal = {-wpos_edge_dir[1],
                                         wpos_edge_dir[0]}; // axis

    float a_min = FLT_MAX, a_max = -FLT_MAX;
    for (uint32_t j = 0; j < num_vertices_a; ++j) {
      const math::vec2 wpos_vertex =
          local_to_world(pos_a, angle_rad_a, scale_a, vertices_a[j]);
      float t =
          project_point_on_axis(wpos_vertex, wpos_edge.a, wpos_edge_normal);
      a_min = std::min(a_min, t);
      a_max = std::max(a_max, t);
    }

    float b_min = FLT_MAX, b_max = -FLT_MAX;
    for (uint32_t j = 0; j < num_vertices_b; ++j) {
      const math::vec2 wpos_vertex =
          local_to_world(pos_b, angle_rad_b, scale_b, vertices_b[j]);
      float t =
          project_point_on_axis(wpos_vertex, wpos_edge.a, wpos_edge_normal);
      b_min = std::min(b_min, t);
      b_max = std::max(b_max, t);
    }

    if (a_max < b_min || b_max < a_min) {
      found_separating_axis = true;
      break;
    }
  }

  if (!found_separating_axis) {
    narrow->narrow_collisions[narrow->num_narrow_collisions++] = {a, b};
  }
}

static void narrow_phase(CollisionSystem2D *system) {
  CollisionSystem2D::Frame::BroadPhase *broad = &system->frame.broad_phase;

  for (uint32_t i = 0; i < broad->num_broad_collisions; ++i) {
    CollisionSystem2D::ColliderPair *pair = &broad->broad_collisions[i];

    CollisionSystem2D::Type a_type = system->types[pair->a];
    CollisionSystem2D::Type b_type = system->types[pair->b];

    if (a_type == CollisionSystem2D::Circle &&
        b_type == CollisionSystem2D::Circle) {
      circle_circle_check(system, pair->a, pair->b);
    }
    if (a_type == CollisionSystem2D::Quad &&
        b_type == CollisionSystem2D::Quad) {
      // quad_quad_check(system, pair->a, pair->b);
    }
    if (a_type == CollisionSystem2D::Convex &&
        b_type == CollisionSystem2D::Convex) {
      convex_convex_check(system, pair->a, pair->b);
    }

    if (a_type == CollisionSystem2D::Circle &&
        b_type == CollisionSystem2D::Quad) {
      circle_quad_check(system, pair->a, pair->b);
    }
    if (a_type == CollisionSystem2D::Quad &&
        b_type == CollisionSystem2D::Circle) {
      circle_quad_check(system, pair->b, pair->a);
    }

    if (a_type == CollisionSystem2D::Quad &&
        b_type == CollisionSystem2D::Convex) {
      // quad_convex_check(system, pair->a, pair->b);
    }
    if (a_type == CollisionSystem2D::Convex &&
        b_type == CollisionSystem2D::Quad) {
      // quad_convex_check(system, pair->b, pair->a);
    }

    if (a_type == CollisionSystem2D::Circle &&
        b_type == CollisionSystem2D::Convex) {
      // circle_convex_check(system, pair->a, pair->b);
    }
    if (a_type == CollisionSystem2D::Circle &&
        b_type == CollisionSystem2D::Convex) {
      // circle_convex_check(system, pair->b, pair->a);
    }
  }
}

void detect_collisions(CollisionSystem2D *system) {
  prepare_frame(system);
  broad_phase(system);
  narrow_phase(system);
}

} // namespace SAT
