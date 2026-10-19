#include "physics/physics.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <limits>

void set_regular_polygon_verts(Physics2D::ConvexCollider *c, float radius,
                               uint32_t sides) {
  assert(c);
  assert(radius > 0.0f);
  assert(sides >= 3);

  const float step = 2.0f * math::PI / static_cast<float>(sides);
  const float start = math::PI * 0.5f;

  for (uint32_t i = 0; i < sides; ++i) {
    const float a = start + static_cast<float>(i) * step;
    c->local_verts[i] = {radius * std::cos(a), radius * std::sin(a)};
  }
  c->num_local_verts = sides;
}

math::vec2 transform_point(math::vec2 p, Physics2D::Transform t) {
  const float c = std::cos(t.angle_rad);
  const float s = std::sin(t.angle_rad);

  const float scale = 1.0f;
  const float sx = scale * p[0];
  const float sy = scale * p[1];

  return {t.position[0] + c * sx - s * sy, t.position[1] + s * sx + c * sy};
}

Handle create_physics_material(Physics2D *p,
                               const Physics2D::PhysicsMaterial m) {
  assert(p);
  Handle h = p->materials.create_handle();
  assert(h.valid());
  *p->materials.get_data(h) = m;
  return h;
}

void destroy_physics_material(Physics2D *p, Handle h) {
  assert(p);
  assert(h.valid());
  p->materials.destroy_handle(h);
}

static Physics2D::BBox get_world_bbox_circle(const Physics2D::CircleCollider *c,
                                             Physics2D::Transform t) {
  Physics2D::BBox bb = {};
  bb.a = {t.position[0] - c->radius, t.position[1] - c->radius};
  bb.b = {t.position[0] + c->radius, t.position[1] + c->radius};
  return bb;
}

static Physics2D::BBox get_world_bbox_convex(const Physics2D::ConvexCollider *c,
                                             Physics2D::Transform t) {
  static const float inf = std::numeric_limits<float>::infinity();

  math::vec2 min = {inf, inf};
  math::vec2 max = {-inf, -inf};

  for (uint32_t i = 0; i < c->num_local_verts; i++) {
    const math::vec2 w = transform_point(c->local_verts[i], t);
    min[0] = std::min(min[0], w[0]);
    min[1] = std::min(min[1], w[1]);
    max[0] = std::max(max[0], w[0]);
    max[1] = std::max(max[1], w[1]);
  }

  return Physics2D::BBox{min, max};
}

static Handle
get_or_create_circle_collider(Physics2D *p,
                              const Physics2D::CircleCollider *rhs) {
  Handle h = p->circle_cols.get_where(
      [&](Physics2D::CircleCollider &lhs) { return lhs == *rhs; });

  if (!h.valid()) {
    // Create circle col
    h = p->circle_cols.create_handle();
    Physics2D::CircleCollider *c = p->circle_cols.get_data(h);
    *c = *rhs; // store the data
  }

  return h;
}

static Handle
get_or_create_convex_collider(Physics2D *p,
                              const Physics2D::ConvexCollider *rhs) {
  Handle h = p->convex_cols.get_where(
      [&](Physics2D::ConvexCollider &lhs) { return lhs == *rhs; });

  if (!h.valid()) {
    // Create circle col
    h = p->convex_cols.create_handle();
    Physics2D::ConvexCollider *c = p->convex_cols.get_data(h);
    *c = *rhs; // store the data
  }

  return h;
}

Handle create_body_2d(Physics2D *p, const PhysicsBodyCreateInfo *ci) {
  assert(p);
  assert(ci);

  Handle bh = p->bodies.create_handle();
  Physics2D::PhysicsBody *b = p->bodies.get_data(bh);

  // Create once and reuse colliders:
  // Fetches cached collider and bbox if those exist
  // This prevents the duplication of existing and
  // potentially large colliders (large lists of vertices)
  // and avoids recalculation of bboxes
  Handle ch = INVALID_HANDLE;
  switch (ci->collider_type) {
  case Physics2D::ColliderType::Circle:
    ch = get_or_create_circle_collider(p, &ci->circle);
    break;
  case Physics2D::ColliderType::Convex:
    ch = get_or_create_convex_collider(p, &ci->convex);
    break;

    // Body can have no assigned collider
  case Physics2D::ColliderType::None:
  default:
    break;
  }

  // Golden-ratio hue spreading: consecutive handles get well-separated hues
  constexpr float golden = 0.61803398875f;

  // Fold generation in as a separate offset so reused slots get a different
  // color
  float h =
      std::fmod((float)bh.index * golden + (float)bh.generation * 0.173f, 1.0f);

  float s = 1.0f;
  float v = 1.0f;

  b->transform = ci->transform;
  b->hsv_color = math::vec3{h, s, v};
  b->body_type = ci->body_type;
  b->collider_type = ci->collider_type;
  b->collider_handle = ch;
  b->material_handle = ci->material;

  return bh;
}

void destroy_body_2d(Physics2D *p, Handle h) {
  assert(p);
  assert(h.valid());

  p->bodies.destroy_handle(h);

  // collider and its local bbox stay in memory,
  // in case user creates a new body with the same properties,
  // so that those dont need to be recalculated and duplicated in memory
}

static float restitution(const Physics2D::PhysicsMaterial *a,
                         const Physics2D::PhysicsMaterial *b) {
  // typically mode with higher priority wins:
  // Maximum > Multiply > Minimum > Average
  Physics2D::RestitutionMode mode =
      std::max(a->restitutionMode, b->restitutionMode);

  switch (mode) {
  case Physics2D::RestitutionMode::Average:
    return (a->restitution + b->restitution) * 0.5f;
  case Physics2D::RestitutionMode::Minimum:
    return std::min(a->restitution, b->restitution);
  case Physics2D::RestitutionMode::Multiply:
    return a->restitution * b->restitution;
  case Physics2D::RestitutionMode::Maximum:
    return std::max(a->restitution, b->restitution);
  }
  return 0.0f;
}

static bool convex_convex_check(Physics2D *p, Handle a, Handle b,
                                Physics2D::Collision *out) {
  Physics2D::Frame::NarrowPhase *narrow = &p->frame.nphase;

  Physics2D::PhysicsBody *a_body = p->bodies.get_data(a);
  Physics2D::PhysicsBody *b_body = p->bodies.get_data(b);

  const Physics2D::Transform &a_transform = a_body->transform;
  const Physics2D::Transform &b_transform = b_body->transform;
  Physics2D::ConvexCollider *a_convex =
      p->convex_cols.get_data(a_body->collider_handle);
  Physics2D::ConvexCollider *b_convex =
      p->convex_cols.get_data(b_body->collider_handle);
  const auto &a_verts = a_convex->local_verts;
  const uint32_t num_vertices_a = a_convex->num_local_verts;
  const auto &b_verts = b_convex->local_verts;
  const uint32_t num_vertices_b = b_convex->num_local_verts;

  assert(num_vertices_a >= 3);
  assert(num_vertices_b >= 3);
  assert(num_vertices_a <= Physics2D::MAX_VERTS_PER_CONVEX);
  assert(num_vertices_b <= Physics2D::MAX_VERTS_PER_CONVEX);

  auto is_same_dir = [&](const math::vec2 &dir_a, const math::vec2 &dir_b) {
    return std::fabs(math::dot(dir_a, dir_b)) >= 1.0f - 1e-6f;
  };

  auto &unique_wpos_edges = narrow->temp_unique_edges;
  uint32_t num_unique_edges = 0;

  auto add_edges_closed = [&](const auto &vertices, uint32_t num_vertices,
                              Physics2D::Transform t) {
    for (uint32_t i = 0; i < num_vertices; ++i) {
      math::vec2 wpos_edge_a = transform_point(vertices[i], t);
      math::vec2 wpos_edge_b =
          transform_point(vertices[(i + 1) % num_vertices], t);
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

      assert(num_unique_edges + 1 <= Physics2D::MAX_TEMP_UNIQUE_EDGES);
      unique_wpos_edges[num_unique_edges++] = {wpos_edge_a, wpos_edge_b};
    }
  };

  add_edges_closed(a_verts, num_vertices_a, a_transform);
  const uint32_t num_unique_edges_from_a = num_unique_edges;
  add_edges_closed(b_verts, num_vertices_b, b_transform);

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
    const Physics2D::Edge &wpos_edge = unique_wpos_edges[i];
    const math::vec2 wpos_edge_dir = math::normalize(wpos_edge.b - wpos_edge.a);
    const math::vec2 wpos_edge_normal =
        math::normalize({-wpos_edge_dir[1], wpos_edge_dir[0]});

    float a_min = FLT_MAX, a_max = -FLT_MAX;
    for (uint32_t j = 0; j < num_vertices_a; ++j) {
      const math::vec2 wpos_vertex = transform_point(a_verts[j], a_transform);
      float t =
          project_point_on_axis(wpos_vertex, wpos_edge.a, wpos_edge_normal);
      a_min = std::min(a_min, t);
      a_max = std::max(a_max, t);
    }

    float b_min = FLT_MAX, b_max = -FLT_MAX;
    for (uint32_t j = 0; j < num_vertices_b; ++j) {
      const math::vec2 wpos_vertex = transform_point(b_verts[j], b_transform);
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

    const Physics2D::Transform &ref_transform =
        ref_from_a ? a_transform : b_transform;
    const auto &ref_verts = ref_from_a ? a_verts : b_verts;
    const uint32_t ref_num_verts = ref_from_a ? num_vertices_a : num_vertices_b;

    // Outward normal of edge i is (d.y, -d.x) for CCW winding
    auto ref_wv = [&](uint32_t i) {
      return transform_point(ref_verts[i], ref_transform);
    };

    math::vec2 best_a{}, best_b{};
    float best_dot = -FLT_MAX;
    for (uint32_t i = 0; i < ref_num_verts; ++i) {
      math::vec2 va = ref_wv(i);
      math::vec2 vb = ref_wv((i + 1) % ref_num_verts);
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

    *out = Physics2D::Collision{
        .body_a = a,
        .body_b = b,
        .point = edge_center,
        .normal = collision_normal,
        .depth = min_overlap,
    };

    return true;
  } else {
    *out = Physics2D::Collision{};
    return false;
  }
}

static void physics_step(Physics2D *p, float t) {
  Physics2D::Frame &frame = p->frame;
  Physics2D::Frame::BroadPhase &bphase = frame.bphase;
  Physics2D::Frame::NarrowPhase &nphase = frame.nphase;

  // Constants
  static const float step = Physics2D::FIXED_DT;
  static const math::vec2 g = math::vec2{0, -9.81f};

  // Integrate positions and velocities (semi-implicit Euler)
  {
    p->bodies.for_each([&](Handle h, Physics2D::PhysicsBody &b) {
      if (b.body_type == Physics2D::BodyType::Static) {
        // Don't update static bodies
        return;
      }

      Physics2D::Transform &tform = b.transform;
      math::vec2 p = tform.position;
      math::vec2 v = b.velocity;
      const float m = b.mass;

      // const math::vec2 F_gravity = m * g;
      // const math::vec2 F = F_gravity;
      const math::vec2 F = {0, 0};
      const math::vec2 a = F / m;

      b.velocity += a * step;
      tform.position += v * step;
    });
  }

  // Broad Phase
  {
    Physics2D::Frame::BroadPhase &bphase = frame.bphase;

    auto body_has_collider = [](Physics2D::PhysicsBody &b) {
      return b.collider_handle.valid() &&
             b.collider_type != Physics2D::ColliderType::None;
    };

    // Compute axis-aligned world-space bboxes
    // and collect bbox start- and endpoints
    bphase.num_wspace_bboxes = 0;
    bphase.num_bbox_end_points = 0;
    p->bodies.for_each([&](Handle h, Physics2D::PhysicsBody &b) {
      if (!body_has_collider(b))
        return;

      Physics2D::BBox bb = {};
      switch (b.collider_type) {
      case Physics2D::ColliderType::Circle: {
        Physics2D::CircleCollider *circle =
            p->circle_cols.get_data(b.collider_handle);
        bb = get_world_bbox_circle(circle, b.transform);
        break;
      }
      case Physics2D::ColliderType::Convex: {
        Physics2D::ConvexCollider *convex =
            p->convex_cols.get_data(b.collider_handle);
        bb = get_world_bbox_convex(convex, b.transform);
        break;
      }
      }

      const uint32_t bbox_idx = bphase.num_wspace_bboxes++;
      bphase.wspace_bboxes[bbox_idx] = bb;

      // starting point
      bphase.bbox_end_points[bphase.num_bbox_end_points++] = {
          .body = h,
          .bbox_idx = bbox_idx,
          .point = bb.a[0],
          .is_starting_point = true,
      };

      // end point
      bphase.bbox_end_points[bphase.num_bbox_end_points++] = {
          .body = h,
          .bbox_idx = bbox_idx,
          .point = bb.b[0],
          .is_starting_point = false,
      };
    });

    // Sort bbox endpoints (small to big)
    std::sort(bphase.bbox_end_points.begin(),
              bphase.bbox_end_points.begin() + bphase.num_bbox_end_points,
              [](const auto &a, const auto &b) {
                if (a.point != b.point)
                  return a.point < b.point;

                // At the same coordinate, starts must come before ends
                if (a.is_starting_point != b.is_starting_point)
                  return a.is_starting_point;

                // Just pick the other one, if points are on top
                return a.body.index < b.body.index;
              });

    // Traverse the sorted end points and create possible collider pairs
    bphase.num_active = 0;
    bphase.num_sweep_collisions = 0;
    for (uint32_t i = 0; i < bphase.num_bbox_end_points; ++i) {
      Physics2D::Frame::BroadPhase::SweepAndSortBBoxAxisEndPoint *point =
          &bphase.bbox_end_points[i];

      if (point->is_starting_point) {
        // All previous active end points are possible collisions, when the
        // bbox_end_points is sorted
        for (uint32_t j = 0; j < bphase.num_active; ++j) {
          bphase.sweep_collisions[bphase.num_sweep_collisions++] =
              Physics2D::Frame::BroadPhase::ColliderPair{
                  .body_a = point->body, // current sorted
                  .bbox_a_idx = point->bbox_idx,
                  .body_b = bphase.active_list[j]->body, // from active list
                  .bbox_b_idx = bphase.active_list[j]->bbox_idx,
              };
        }

        // is starting point, start recording possible collisions
        bphase.active_list[bphase.num_active++] = point;
      } else {
        // is end point, all collisions have been recorded

        // Find corresponding active starting point (that is to be removed)
        // and swap with last to maintain a dense array Then decrement the
        // number of active colliders
        bool found = false;
        for (uint32_t current_idx = 0; current_idx < bphase.num_active;
             ++current_idx) {
          Physics2D::Frame::BroadPhase::SweepAndSortBBoxAxisEndPoint
              *starting_point = bphase.active_list[current_idx];
          assert(starting_point->is_starting_point);

          // If found, swap the starting point with the last element and
          // decrease the number of active colliders
          if (starting_point->body == point->body) {
            const uint32_t last_idx = bphase.num_active - 1;

            std::swap(bphase.active_list[current_idx],
                      bphase.active_list[last_idx]);

            // Remove last element
            bphase.num_active--;

            found = true;
            break;
          }
        }
        assert(found);
      }
    }

    // Test y-intersect on sweep pairs to find broad phase collider pairs
    bphase.num_broad_collisions = 0;
    for (uint32_t i = 0; i < bphase.num_sweep_collisions; ++i) {
      Physics2D::Frame::BroadPhase::ColliderPair *pair =
          &bphase.sweep_collisions[i];

      Physics2D::BBox a = bphase.wspace_bboxes[pair->bbox_a_idx];
      Physics2D::BBox b = bphase.wspace_bboxes[pair->bbox_b_idx];

      float aay = a.a[1];
      float aby = a.b[1];
      float bay = b.a[1];
      float bby = b.b[1];

      const bool y_overlap = (aay <= bby) && (bay <= aby);
      if (y_overlap) {
        bphase.broad_collisions[bphase.num_broad_collisions++] = *pair;
      }
    }
  }

  // Narrow Phase
  {
    nphase.num_narrow_collisions = 0;
    for (uint32_t i = 0; i < bphase.num_broad_collisions; ++i) {
      Physics2D::Frame::BroadPhase::ColliderPair *pair =
          &bphase.broad_collisions[i];

      Physics2D::PhysicsBody *a = p->bodies.get_data(pair->body_a);
      Physics2D::PhysicsBody *b = p->bodies.get_data(pair->body_b);

      Physics2D::ColliderType a_type = a->collider_type;
      Physics2D::ColliderType b_type = b->collider_type;

      if (a_type == Physics2D::ColliderType::Convex &&
          b_type == Physics2D::ColliderType::Convex) {
        Physics2D::Collision collision = {};

        // Uses Separated Axis Theorem:
        if (convex_convex_check(p, pair->body_a, pair->body_b, &collision)) {
          nphase.narrow_collisions[nphase.num_narrow_collisions++] = collision;
        }
      }
    }
  }

  // Resolve Narrow Collisions
  {
    for (uint32_t i = 0; i < nphase.num_narrow_collisions; i++) {
      const Physics2D::Collision &collision = nphase.narrow_collisions[i];

      Physics2D::PhysicsBody *a = p->bodies.get_data(collision.body_a);
      Physics2D::PhysicsBody *b = p->bodies.get_data(collision.body_b);

      const bool a_static = a->body_type == Physics2D::BodyType::Static;
      const bool b_static = b->body_type == Physics2D::BodyType::Static;

      // Static bodies have infinite mass
      float inv_m1 = a_static ? 0.0f : 1.0f / a->mass;
      float inv_m2 = b_static ? 0.0f : 1.0f / b->mass;

      if (inv_m1 + inv_m2 == 0.0f)
        continue; // two statics

      Physics2D::PhysicsMaterial *ma =
          p->materials.get_data(a->material_handle);
      Physics2D::PhysicsMaterial *mb =
          p->materials.get_data(b->material_handle);

      float e = restitution(ma, mb);

      math::vec2 u1 = a->velocity; // initial velocity
      math::vec2 u2 = b->velocity; // initial velocity
      math::vec2 u_rel = u2 - u1;  // initial relative velocity

      math::vec2 n = collision.normal;
      float u_rel_n = math::dot(u_rel, n); // project to normal

      if (u_rel_n > 0.0f)
        continue; // already separating, no impulse

      float J_scalar = -((1.0f + e) * u_rel_n) / (inv_m1 + inv_m2);
      math::vec2 J = J_scalar * n; // Collision impulse force

      if (a->body_type != Physics2D::BodyType::Static)
        a->velocity -= J * inv_m1;
      if (b->body_type != Physics2D::BodyType::Static)
        b->velocity += J * inv_m2;

      const float total_inv = inv_m1 + inv_m2;
      math::vec2 correction = n * (collision.depth / total_inv);
      a->transform.position -= correction * inv_m1;
      b->transform.position += correction * inv_m2;
    }
  }
}

void update_physics(Physics2D *p, float dt, float t) {
  p->accumulator += std::min(dt, 0.25f); // clamp to avoid the "spiral of death"

  while (p->accumulator >= Physics2D::FIXED_DT) {
    physics_step(p, t);
    p->accumulator -= Physics2D::FIXED_DT;
  }
}
