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

  Collider h = create_collider_slot(system, CollisionSystem2D::Type::Convex);
  assert(h.valid());
  if (!h.valid())
    return h;

  const uint32_t d = system->slots[h.index].dense_idx;

  system->positions[d] = pos;
  system->rotations[d] = angle_rad;
  system->scales[d] = scale;
  system->shapes[d].vertices = local_vertices;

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
      system->shapes[dense] = system->shapes[last];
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

static BoundingBox2D compute_bbox_circle(math::vec2 pos, float scale,
                                         float radius) {
  const float r = radius * scale;

  BoundingBox2D bb;
  bb.a = math::vec(pos[0] - r, pos[1] - r);
  bb.b = math::vec(pos[0] + r, pos[1] + r);
  return bb;
}

static BoundingBox2D compute_bbox_quad(math::vec2 pos, float angle_rad,
                                       float scale, math::vec2 half_extents) {
  const float hx = half_extents[0];
  const float hy = half_extents[1];

  const math::vec2 corners[4] = {
      local_to_world(pos, angle_rad, scale, math::vec2{-hx, -hy}),
      local_to_world(pos, angle_rad, scale, math::vec2{+hx, -hy}),
      local_to_world(pos, angle_rad, scale, math::vec2{+hx, +hy}),
      local_to_world(pos, angle_rad, scale, math::vec2{-hx, +hy}),
  };

  BoundingBox2D bb;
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
static BoundingBox2D
compute_bbox_convex(math::vec2 pos, float angle_rad, float scale,
                    const std::vector<math::vec2> &local_vertices) {
  BoundingBox2D bb;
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
}

static void compute_world_space_bboxes(CollisionSystem2D *system) {
  CollisionSystem2D::Frame::BroadPhase *broad = &system->frame.broad_phase;

  for (uint32_t i = 0; i < system->num_colliders; ++i) {
    const math::vec2 pos = system->positions[i];
    const float angle_rad = system->rotations[i];
    const float scale = system->scales[i];

    switch (system->types[i]) {
    case CollisionSystem2D::Type::Circle: {
      const CircleCollider2D &circle = system->circles[i];
      broad->bboxes[i] = compute_bbox_circle(pos, scale, circle.radius);
      break;
    }
    case CollisionSystem2D::Type::Quad: {
      const QuadCollider2D &quad = system->quads[i];
      broad->bboxes[i] =
          compute_bbox_quad(pos, angle_rad, scale, quad.half_extents);
      break;
    }
    case CollisionSystem2D::Type::Convex: {
      const ConvexShapeCollider2D &shape = system->shapes[i];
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
    broad->bbox_end_points[broad->num_end_points++] = BBoxAxisEndPoint{
        .collider_idx = i,
        .point = broad->bboxes[i].a[x_idx],
        .is_starting_point = true,
    };
    broad->bbox_end_points[broad->num_end_points++] = BBoxAxisEndPoint{
        .collider_idx = i,
        .point = broad->bboxes[i].b[x_idx],
        .is_starting_point = false,
    };
  }

  // Sort bbox endpoints (small to big)
  std::sort(broad->bbox_end_points.begin(),
            broad->bbox_end_points.begin() + broad->num_end_points,
            [](const BBoxAxisEndPoint &a, const BBoxAxisEndPoint &b) {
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

    BBoxAxisEndPoint *end_point = &broad->bbox_end_points[i];

    // Add or remove active collider
    if (broad->bbox_end_points[i].is_starting_point) {

      // All previous active end points are possible collisions, when the
      // bbox_end_points is sorted
      for (uint32_t j = 0; j < broad->num_active; ++j) {
        broad->sweep_collisions[broad->num_sweep_collisions++] = ColliderPair{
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
        BBoxAxisEndPoint *starting_point = broad->active_list[current_idx];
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
    ColliderPair *pair = &broad->sweep_collisions[i];

    BoundingBox2D a = broad->bboxes[pair->a];
    BoundingBox2D b = broad->bboxes[pair->b];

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

static void narrow_phase(CollisionSystem2D *system) {
  CollisionSystem2D::Frame::BroadPhase *broad = &system->frame.broad_phase;

  for (uint32_t i = 0; i < broad->num_broad_collisions; ++i) {
    ColliderPair *pair = &broad->broad_collisions[i];

    CollisionSystem2D::Type a_type = system->types[pair->a];
    CollisionSystem2D::Type b_type = system->types[pair->b];

    if (a_type == CollisionSystem2D::Circle &&
        b_type == CollisionSystem2D::Circle) {
      // Both are circles, do circle collision test
      math::vec2 pos_a = system->positions[pair->a];
      math::vec2 pos_b = system->positions[pair->b];
      float rad_a = system->circles[pair->a].radius;
      float rad_b = system->circles[pair->b].radius;

      // If the distance between the circles is smaller than their combined
      // radius, they must be colliding
      if (math::length(pos_b - pos_a) <= rad_a + rad_b) {
        printf("CIRCLE COLLISION!\n");
      }
    }
  }
}

void detect_collisions(CollisionSystem2D *system) {
  prepare_frame(system);
  broad_phase(system);
  narrow_phase(system);
}

} // namespace SAT
