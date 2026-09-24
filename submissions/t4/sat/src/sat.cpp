#include "sat/sat.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace SAT {

static const float PI = std::numbers::pi_v<float>;

std::vector<math::vec2> get_regular_polygon_verts(float radius,
                                                  uint32_t sides) {
  assert(radius > 0.0f);
  assert(sides >= 3);

  std::vector<math::vec2> verts;
  verts.reserve(sides);

  const float step = 2.0f * PI / static_cast<float>(sides);
  const float start = PI * 0.5f;

  for (uint32_t i = 0; i < sides; ++i) {
    const float a = start + static_cast<float>(i) * step;
    verts.emplace_back(radius * std::cos(a), radius * std::sin(a));
  }
  return verts;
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

Collider
create_collider_convex_2d(CollisionSystem2D *system,
                          const std::vector<math::vec2> &local_vertices,
                          math::vec2 pos, float angle_rad, float scale) {
  assert(system);
  assert(!local_vertices.empty());
  assert(local_vertices.size() >= 3);
  assert(local_vertices.size() <= CollisionSystem2D::MAX_VERTICES_PER_CONVEX);

  // Check convexity and winding (CCW)
  for (size_t i = 0; i < local_vertices.size(); ++i) {
    const auto &a = local_vertices[i];
    const auto &b = local_vertices[(i + 1) % local_vertices.size()];
    const auto &c = local_vertices[(i + 2) % local_vertices.size()];
    float cross = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]);
    assert(cross > 0.0f); // all cross products must have same sign
  }

  Collider h = create_collider_slot(system, CollisionSystem2D::Type::Convex);
  assert(h.valid());
  if (!h.valid())
    return h;

  const uint32_t d = system->slots[h.index].dense_idx;

  system->positions[d] = pos;
  system->rotations[d] = angle_rad;
  system->scales[d] = scale;

  CollisionSystem2D::ConvexShapeCollider *shape = &system->convex_shapes[d];
  const size_t n =
      std::min(local_vertices.size(), shape->local_vertices.size());
  std::copy_n(local_vertices.begin(), n, shape->local_vertices.begin());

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

    // Move last dense element into the hole
    system->positions[dense] = system->positions[last];
    system->rotations[dense] = system->rotations[last];
    system->scales[dense] = system->scales[last];
    system->types[dense] = last_type;

    switch (last_type) {
    case CollisionSystem2D::Type::Circle:
      system->circles[dense] = system->circles[last];
      break;

    case CollisionSystem2D::Type::Convex:
      system->convex_shapes[dense] = system->convex_shapes[last];
      break;
    default:
      break;
    }

    // Fix the moved element's stable handle dense mapping
    const uint32_t moved_slot = system->dense_to_slot[last];
    system->slots[moved_slot].dense_idx = dense;
    system->dense_to_slot[dense] = moved_slot;
  }

  // Invalidate destroyed handle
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

static CollisionSystem2D::BoundingBox compute_bbox_convex(
    math::vec2 pos, float angle_rad, float scale,
    const std::array<math::vec2, CollisionSystem2D::MAX_VERTICES_PER_CONVEX>
        &local_vertices) {
  CollisionSystem2D::BoundingBox bb;

  static const float inf = std::numeric_limits<float>::infinity();
  bb.a = math::vec(inf, inf);
  bb.b = math::vec(-inf, -inf);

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
    case CollisionSystem2D::Type::Convex: {
      const CollisionSystem2D::ConvexShapeCollider &shape =
          system->convex_shapes[i];
      broad->bboxes[i] =
          compute_bbox_convex(pos, angle_rad, scale, shape.local_vertices);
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
        CollisionSystem2D::SweepAndSortBBoxAxisEndPoint{
            .collider_idx = i,
            .point = broad->bboxes[i].a[x_idx],
            .is_starting_point = true,
        };
    broad->bbox_end_points[broad->num_end_points++] =
        CollisionSystem2D::SweepAndSortBBoxAxisEndPoint{
            .collider_idx = i,
            .point = broad->bboxes[i].b[x_idx],
            .is_starting_point = false,
        };
  }

  // Sort bbox endpoints (small to big)
  std::sort(broad->bbox_end_points.begin(),
            broad->bbox_end_points.begin() + broad->num_end_points,
            [](const CollisionSystem2D::SweepAndSortBBoxAxisEndPoint &a,
               const CollisionSystem2D::SweepAndSortBBoxAxisEndPoint &b) {
              if (a.point != b.point)
                return a.point < b.point;

              // At the same coordinate, starts must come before ends
              if (a.is_starting_point != b.is_starting_point)
                return a.is_starting_point;

              return a.collider_idx < b.collider_idx;
            });

  // Traverse the sorted end points and create possible collider pairs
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

    CollisionSystem2D::SweepAndSortBBoxAxisEndPoint *end_point =
        &broad->bbox_end_points[i];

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
        CollisionSystem2D::SweepAndSortBBoxAxisEndPoint *starting_point =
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
    narrow->narrow_collisions[narrow->num_narrow_collisions++] = {a, b};
  }
}

static void convex_convex_check(CollisionSystem2D *system, uint32_t a,
                                uint32_t b) {
  CollisionSystem2D::Frame::NarrowPhase *narrow = &system->frame.narrow_phase;

  // Find every unique edge between the shapes
  //
  // For every unique edge, project both shape's vertices to that edge's
  // normal-axis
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

  const auto &vertices_a = system->convex_shapes[a].local_vertices;
  const auto &vertices_b = system->convex_shapes[b].local_vertices;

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

  auto is_same_dir = [&](const math::vec2 &normalized_dir_a,
                         const math::vec2 &normalized_dir_b) {
    // ULP (Unit in Last Place) = smallest float step near a value
    // Near 1.0, one ULP is about FLT_EPSILON (~1.19e-7)
    // But after normalize + dot, error is often several ULPs
    // So FLT_EPSILON is too tight
    // 1e-6 is about 8 ULPs
    //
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
    // 1e-6f is about 0.08 degrees, which seems to be a good default (8-16 ULPs)
    return std::fabs(math::dot(normalized_dir_a, normalized_dir_b)) >=
           1.0f - 1e-6f;
  };

  auto add_edges_closed = [&](const auto &vertices, uint32_t num_vertices,
                              math::vec2 position, float angle_rad,
                              float scale) {
    for (uint32_t i = 0; i < num_vertices; ++i) {
      math::vec2 wpos_edge_a =
          local_to_world(position, angle_rad, scale, vertices[i]);
      math::vec2 wpos_edge_b = local_to_world(position, angle_rad, scale,
                                              vertices[(i + 1) % num_vertices]);
      math::vec2 edge_dir = math::normalize(wpos_edge_b - wpos_edge_a);

      // Filter unique edges
      bool skip = false;
      for (uint32_t n = 0; n < num_unique_edges; ++n) {
        math::vec2 stored_dir =
            math::normalize(unique_wpos_edges[n].b - unique_wpos_edges[n].a);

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

  add_edges_closed(vertices_a, num_vertices_a, pos_a, angle_rad_a, scale_a);
  const uint32_t num_unique_edges_from_a = num_unique_edges;
  add_edges_closed(vertices_b, num_vertices_b, pos_b, angle_rad_b, scale_b);

  // Iterate over unique edges and project vertices on the edge normals
  float min_overlap = FLT_MAX;
  math::vec2 collision_normal = {0.0f, 0.0f};
  math::vec2 edge_center = {0.0f, 0.0f};
  bool found_separating_axis = false;
  bool ref_from_a = false;

  auto project_point_on_axis = [](const math::vec2 &point,
                                  const math::vec2 &origin,
                                  const math::vec2 &direction) {
    float dd = math::dot(direction, direction);
    return math::dot(point - origin, direction) / dd;
  };

  for (uint32_t i = 0; i < num_unique_edges; ++i) {
    const CollisionSystem2D::Edge &wpos_edge = unique_wpos_edges[i];
    const math::vec2 wpos_edge_dir = math::normalize(wpos_edge.b - wpos_edge.a);
    const math::vec2 wpos_edge_normal =
        math::normalize({-wpos_edge_dir[1], wpos_edge_dir[0]});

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

    const float overlap_a_to_b = a_max - b_min;
    const float overlap_b_to_a = b_max - a_min;

    if (overlap_a_to_b < 0.0f || overlap_b_to_a < 0.0f) {
      found_separating_axis = true;
      break;
    }

    float overlap;
    math::vec2 normal;

    if (overlap_a_to_b < overlap_b_to_a) {
      overlap = overlap_a_to_b;
      normal = wpos_edge_normal;
    } else {
      overlap = overlap_b_to_a;
      normal = -wpos_edge_normal;
    }

    if (overlap < min_overlap) {
      min_overlap = overlap;
      collision_normal = normal;
      edge_center = (wpos_edge.a + wpos_edge.b) * 0.5f;
      ref_from_a = (i < num_unique_edges_from_a);
    }
  }

  if (!found_separating_axis) {
    const math::vec2 edge_normal =
        ref_from_a ? collision_normal : -collision_normal;

    const uint32_t ref_shape = ref_from_a ? a : b;
    const auto &rverts = system->convex_shapes[ref_shape].local_vertices;
    const uint32_t rn = system->convex_shapes[ref_shape].num_vertices;
    const math::vec2 rpos = system->positions[ref_shape];
    const float rang = system->rotations[ref_shape];
    const float rscale = system->scales[ref_shape];

    // Outward normal of edge i is (d.y, -d.x) for CCW winding
    auto ref_wv = [&](uint32_t i) {
      return local_to_world(rpos, rang, rscale, rverts[i]);
    };

    math::vec2 best_a{}, best_b{};
    float best_dot = -FLT_MAX;
    for (uint32_t i = 0; i < rn; ++i) {
      math::vec2 va = ref_wv(i);
      math::vec2 vb = ref_wv((i + 1) % rn);
      math::vec2 d = math::normalize(vb - va);
      math::vec2 en = {d[1], -d[0]}; // outward for CCW
      float dot = math::dot(en, edge_normal);
      if (dot > best_dot) {
        best_dot = dot;
        best_a = va;
        best_b = vb;
      }
    }

    edge_center = (best_a + best_b) * 0.5f;

    narrow->narrow_collisions[narrow->num_narrow_collisions++] = {
        a, b, edge_normal, edge_center};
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
    if (a_type == CollisionSystem2D::Convex &&
        b_type == CollisionSystem2D::Convex) {
      convex_convex_check(system, pair->a, pair->b); // SAT
    }

    if (a_type == CollisionSystem2D::Circle &&
        b_type == CollisionSystem2D::Convex) {
      // circle_convex_check(system, pair->a, pair->b);
    }
    if (a_type == CollisionSystem2D::Convex &&
        b_type == CollisionSystem2D::Circle) {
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
