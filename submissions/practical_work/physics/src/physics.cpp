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

Physics2D::BBox get_world_bbox_convex(const Physics2D::ConvexCollider *c,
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

  if (p->bodies.num_alive + 1 > Physics2D::MAX_BODIES) {
    return INVALID_HANDLE;
  }

  Handle bh = p->bodies.create_handle();
  if (!bh.valid())
    return INVALID_HANDLE;

  Physics2D::PhysicsBody *b = p->bodies.get_data(bh);

  // Create once and reuse colliders:
  // Fetches cached collider and bbox if those exist
  // This prevents the duplication of existing and
  // potentially large colliders (large lists of vertices)
  // and avoids recalculation of bboxes
  Handle ch = get_or_create_convex_collider(p, &ci->convex);
  if (!ch.valid()) {
    p->bodies.destroy_handle(bh);
    return INVALID_HANDLE;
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

Handle add_force_2d(Physics2D *p, const ForceCreateInfo *ci) {
  if (p->forces.num_alive + 1 >= Physics2D::MAX_FORCES) {
    return INVALID_HANDLE;
  }
  Handle h = p->forces.create_handle();
  Physics2D::Force *f = p->forces.get_data(h);
  f->lifetime = 0.0f;
  f->should_remove = false;
  f->force = ci->force;
  f->pos = ci->pos;
  f->decay_duration = ci->decay_duration;
  f->decay_fallof = ci->decay_fallof;
  return h;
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

struct WorldPoly {
  math::vec2 v[Physics2D::MAX_VERTS_PER_CONVEX];
  uint32_t n = 0;
};

static void to_world(const Physics2D::ConvexCollider *c,
                     const Physics2D::Transform &t, WorldPoly *out) {
  const float cs = std::cos(t.angle_rad);
  const float sn = std::sin(t.angle_rad);
  out->n = c->num_local_verts;
  for (uint32_t i = 0; i < out->n; ++i) {
    const math::vec2 &p = c->local_verts[i];
    out->v[i] = {t.position[0] + cs * p[0] - sn * p[1],
                 t.position[1] + sn * p[0] + cs * p[1]};
  }
}

static void project(const WorldPoly &poly, const math::vec2 &axis, float *mn,
                    float *mx) {
  float lo = FLT_MAX, hi = -FLT_MAX;
  for (uint32_t i = 0; i < poly.n; ++i) {
    float d = math::dot(poly.v[i], axis);
    lo = std::min(lo, d);
    hi = std::max(hi, d);
  }
  *mn = lo;
  *mx = hi;
}

static bool convex_convex_check(Physics2D *p, Handle a, Handle b,
                                Physics2D::Collision *out) {
  Physics2D::PhysicsBody *a_body = p->bodies.get_data(a);
  Physics2D::PhysicsBody *b_body = p->bodies.get_data(b);

  WorldPoly A, B;
  to_world(p->convex_cols.get_data(a_body->collider_handle), a_body->transform,
           &A);
  to_world(p->convex_cols.get_data(b_body->collider_handle), b_body->transform,
           &B);

  math::vec2 axes[Physics2D::MAX_TEMP_UNIQUE_EDGES];
  uint32_t num_axes = 0;

  auto add_axes = [&](const WorldPoly &poly) {
    for (uint32_t i = 0; i < poly.n; ++i) {
      math::vec2 e = math::normalize(poly.v[(i + 1) % poly.n] - poly.v[i]);
      math::vec2 ax = {-e[1], e[0]};
      bool dup = false;
      for (uint32_t k = 0; k < num_axes; ++k) {
        if (std::fabs(math::dot(ax, axes[k])) >= 1.0f - 1e-6f) {
          dup = true;
          break;
        }
      }
      if (!dup) {
        assert(num_axes < Physics2D::MAX_TEMP_UNIQUE_EDGES);
        axes[num_axes++] = ax;
      }
    }
  };

  add_axes(A);
  const uint32_t num_axes_from_a = num_axes;
  add_axes(B);

  float min_overlap = FLT_MAX;
  math::vec2 collision_normal = {0, 0};
  bool ref_from_a = false;

  for (uint32_t i = 0; i < num_axes; ++i) {
    float a_min, a_max, b_min, b_max;
    project(A, axes[i], &a_min, &a_max);
    project(B, axes[i], &b_min, &b_max);

    const float overlap_a_to_b = a_max - b_min;
    const float overlap_b_to_a = b_max - a_min;

    if (overlap_a_to_b < 0.0f || overlap_b_to_a < 0.0f) {
      *out = Physics2D::Collision{};
      return false; // separating axis, early out
    }

    float overlap;
    math::vec2 normal;
    if (overlap_a_to_b < overlap_b_to_a) {
      overlap = overlap_a_to_b;
      normal = axes[i];
    } else {
      overlap = overlap_b_to_a;
      normal = -axes[i];
    }

    if (overlap < min_overlap) {
      min_overlap = overlap;
      collision_normal = normal;
      ref_from_a = (i < num_axes_from_a);
    }
  }

  // Contact point: center of the reference edge most aligned with the normal
  const math::vec2 edge_normal =
      ref_from_a ? collision_normal : -collision_normal;
  const WorldPoly &ref = ref_from_a ? A : B;

  math::vec2 best_a{}, best_b{};
  float best_dot = -FLT_MAX;
  for (uint32_t i = 0; i < ref.n; ++i) {
    math::vec2 va = ref.v[i];
    math::vec2 vb = ref.v[(i + 1) % ref.n];
    math::vec2 d = math::normalize(vb - va);
    math::vec2 en = {d[1], -d[0]};
    float dot = math::dot(en, edge_normal);
    if (dot > best_dot) {
      best_dot = dot;
      best_a = va;
      best_b = vb;
    }
  }

  *out = Physics2D::Collision{
      .body_a = a,
      .body_b = b,
      .point = (best_a + best_b) * 0.5f,
      .normal = collision_normal,
      .depth = min_overlap,
  };
  return true;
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

      const float m = b.mass;

      const math::vec2 F_gravity = m * g;
      math::vec2 F = F_gravity;

      // apply external (user) forces
      p->forces.for_each([&](Physics2D::Force &f) {
        const math::vec2 delta = b.transform.position - f.pos;
        const float len = math::length(delta);

        // impulse
        if (f.decay_duration <= 1e-6f) {
          F += delta / len * f.force;
          f.should_remove = true; // or erase from the pool
          return;
        }

        // check if dead
        if (f.lifetime >= f.decay_duration) {
          f.should_remove = true;
          return;
        }

        // apply less over lifetime
        const float t = f.lifetime / f.decay_duration;
        const float decay =
            std::pow(1.0f - t, f.decay_fallof); // fallof = curve sharpness

        F += delta / len * f.force * decay;
      });

      const math::vec2 a = F / m;

      b.velocity += a * step;
      b.transform.position += b.velocity * step;
    });
  }

  // Broad Phase
  {
    Physics2D::Frame::BroadPhase &bphase = frame.bphase;

    auto body_has_collider = [](Physics2D::PhysicsBody &b) {
      return b.collider_handle.valid();
    };

    // Compute axis-aligned world-space bboxes
    // and collect bbox start- and endpoints
    bphase.num_wspace_bboxes = 0;
    bphase.num_bbox_end_points = 0;
    p->bodies.for_each([&](Handle h, Physics2D::PhysicsBody &b) {
      if (!body_has_collider(b))
        return;

      Physics2D::ConvexCollider *convex =
          p->convex_cols.get_data(b.collider_handle);
      Physics2D::BBox bb = get_world_bbox_convex(convex, b.transform);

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

                if (a.body.index != b.body.index)
                  return a.body.index < b.body.index;

                return a.body.generation < b.body.generation;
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

      // Uses Separated Axis Theorem:
      Physics2D::Collision collision = {};
      if (convex_convex_check(p, pair->body_a, pair->body_b, &collision)) {
        nphase.narrow_collisions[nphase.num_narrow_collisions++] = collision;
      }
    }
  }

  // Resolve Narrow Collisions
  {
    // Velocity resolution
    constexpr int ITERATIONS = 8;
    for (int it = 0; it < ITERATIONS; ++it) {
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

        const float k_restitution_threshold = 1.0f; // m/s
        if (u_rel_n > 0.0f)
          continue;
        if (-u_rel_n < k_restitution_threshold)
          e = 0.0f;

        float J_scalar = -((1.0f + e) * u_rel_n) / (inv_m1 + inv_m2);
        math::vec2 J = J_scalar * collision.normal;
        a->velocity -= J * inv_m1;
        b->velocity += J * inv_m2;
      }
    }

    // Position correction
    constexpr float SLOP = 0.001f;  // allowed penetration
    constexpr float PERCENT = 0.4f; // Baumgarte factor
    for (uint32_t i = 0; i < nphase.num_narrow_collisions; i++) {
      const Physics2D::Collision &c = nphase.narrow_collisions[i];
      Physics2D::PhysicsBody *a = p->bodies.get_data(c.body_a);
      Physics2D::PhysicsBody *b = p->bodies.get_data(c.body_b);

      float inv_m1 =
          (a->body_type == Physics2D::BodyType::Static) ? 0.0f : 1.0f / a->mass;
      float inv_m2 =
          (b->body_type == Physics2D::BodyType::Static) ? 0.0f : 1.0f / b->mass;
      float total_inv = inv_m1 + inv_m2;
      if (total_inv == 0.0f)
        continue;

      float excess = c.depth - SLOP;
      if (excess <= 0.0f)
        continue;

      math::vec2 corr = c.normal * (PERCENT * excess / total_inv);
      a->transform.position -= corr * inv_m1;
      b->transform.position += corr * inv_m2;
    }
  }

  // Decay and remove forces
  {
    p->num_forces_scratch = 0;

    p->forces.for_each([&](Handle h, Physics2D::Force &f) {
      f.lifetime += Physics2D::FIXED_DT;

      if (f.should_remove) {
        p->forces_scratch[p->num_forces_scratch++] = h;
      }
    });

    for (uint32_t i = 0; i < p->num_forces_scratch; i++) {
      p->forces.destroy_handle(p->forces_scratch[i]);
    }
  }
}

void update_physics(Physics2D *p, float dt, float t) {
  constexpr int MAX_STEPS_PER_FRAME = 2; // safe if fps >= 30

  p->accumulator += dt;
  int steps = 0;
  while (p->accumulator >= Physics2D::FIXED_DT && steps < MAX_STEPS_PER_FRAME) {
    physics_step(p, t);
    p->accumulator -= Physics2D::FIXED_DT;
    ++steps;
  }

  if (p->accumulator >= Physics2D::FIXED_DT)
    p->accumulator = 0.0f;
}
