#pragma once

#include "math/math.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <type_traits>

struct Handle {
  static constexpr uint32_t INVALID_INDEX = 0xFFFFFFFFu;

  uint32_t index = 0xFFFFFFFFu;
  uint32_t generation = 0;

  bool valid() const { return index != Handle::INVALID_INDEX; }

  bool operator==(const Handle &other) const {
    return index == other.index && generation == other.generation;
  }
};

static constexpr Handle INVALID_HANDLE = {Handle::INVALID_INDEX, 0};

template <typename T, uint32_t SIZE> struct Pool {
  struct Slot {
    uint32_t dense_idx = Handle::INVALID_INDEX;
    uint32_t generation = 0;
    uint32_t next_free = Handle::INVALID_INDEX;
  };

  Pool() {
    for (uint32_t i = 0; i < SIZE; ++i) {
      slots[i].dense_idx = Handle::INVALID_INDEX;
      slots[i].generation = 0;
      slots[i].next_free = (i + 1 < SIZE) ? i + 1 : Handle::INVALID_INDEX;
    }
    free_head = SIZE ? 0 : Handle::INVALID_INDEX;
    num_alive = 0;
  }

  std::array<Slot, SIZE> slots = {};
  std::array<uint32_t, SIZE> dense_to_slot = {};
  uint32_t free_head = Handle::INVALID_INDEX;

  std::array<T, SIZE> data = {};
  uint32_t num_alive = 0;

  bool full() const { return free_head == Handle::INVALID_INDEX; }

  bool alive(Handle h) const {
    return h.valid() && h.index < SIZE &&
           slots[h.index].generation == h.generation &&
           slots[h.index].dense_idx != Handle::INVALID_INDEX;
  }

  uint32_t allocate_slot() {
    if (free_head == Handle::INVALID_INDEX) {
      return Handle::INVALID_INDEX;
    }
    assert(free_head < SIZE);
    uint32_t s = free_head;
    free_head = slots[s].next_free;
    slots[s].next_free = Handle::INVALID_INDEX;
    return s;
  }

  void free_slot(uint32_t s) {
    assert(s < SIZE);
    slots[s].next_free = free_head;
    free_head = s;
  }

  Handle create_handle() {
    if (num_alive >= SIZE) {
      return INVALID_HANDLE;
    }

    uint32_t slot = allocate_slot();

    uint32_t dense_idx = num_alive++;
    slots[slot].dense_idx = dense_idx;
    dense_to_slot[dense_idx] = slot;

    return Handle{slot, slots[slot].generation};
  }

  void destroy_handle(Handle h) {
    assert(alive(h));

    uint32_t s = h.index;
    uint32_t dense_idx = slots[s].dense_idx;
    uint32_t last_dense_idx = num_alive - 1;

    if (dense_idx != last_dense_idx) {
      // Swap with the last element to keep the dense array packed
      data[dense_idx] = std::move(data[last_dense_idx]);
      uint32_t last_slot = dense_to_slot[last_dense_idx];
      dense_to_slot[dense_idx] = last_slot;
      slots[last_slot].dense_idx = dense_idx;
    }

    // Reset moved/destroyed slot
    slots[s].dense_idx = Handle::INVALID_INDEX;
    slots[s].generation++; // Invalidate existing handles to this slot
    free_slot(s);

    num_alive--;
  }

  T *get_data(Handle h) {
    if (!alive(h))
      return nullptr;
    uint32_t dense_idx = slots[h.index].dense_idx;
    return &data[dense_idx];
  }

  const T *get_data(Handle h) const {
    if (!alive(h))
      return nullptr;
    uint32_t dense_idx = slots[h.index].dense_idx;
    return &data[dense_idx];
  }

  // Supports both "f(item)" and "f(handle, item)" signatures
  template <typename F> void for_each(F &&f) {
    for (uint32_t i = 0; i < num_alive; ++i) {
      uint32_t slot = dense_to_slot[i];
      Handle h{slot, slots[slot].generation};

      if constexpr (std::is_invocable_v<F, Handle, T &>) {
        f(h, data[i]);
      } else {
        f(data[i]);
      }
    }
  }

  // Supports both "bool f(item)" and "bool f(handle, item)" signatures
  template <typename F> Handle get_where(F &&f) {
    for (uint32_t i = 0; i < num_alive; ++i) {
      uint32_t slot = dense_to_slot[i];
      Handle h{slot, slots[slot].generation};

      if constexpr (std::is_invocable_v<F, Handle, T &>) {
        if (f(h, data[i]))
          return h;
      } else {
        if (f(data[i]))
          return h;
      }
    }
    return INVALID_HANDLE;
  }
};

struct Physics2D {
  static constexpr uint32_t MAX_BODIES = 2048;
  static constexpr uint32_t MAX_MATERIALS = 128;
  static constexpr uint32_t MAX_COLLIDERS = MAX_BODIES * 3;
  static constexpr uint32_t MAX_VERTS_PER_CONVEX = 32;
  static constexpr uint32_t MAX_FORCES = 32;

  static constexpr uint32_t MAX_SWEEP_PAIRS = MAX_BODIES * 128;
  static constexpr uint32_t MAX_BROAD_PAIRS = MAX_BODIES * 128;
  static constexpr uint32_t MAX_NARROW_PAIRS = MAX_BODIES * 4;

  static constexpr float FIXED_DT = 1.0f / 120.0f;
  float accumulator = 0.0f;

  struct Transform {
    math::vec2 position = {0, 0};
    float angle_rad = 0.0f;
  };

  struct BBox {
    math::vec2 a;
    math::vec2 b;

    inline bool is_point_in_bbox(const math::vec2 &p) {
      const float min_x = std::min(a[0], b[0]);
      const float max_x = std::max(a[0], b[0]);
      const float min_y = std::min(a[1], b[1]);
      const float max_y = std::max(a[1], b[1]);

      return p[0] >= min_x && p[0] <= max_x && p[1] >= min_y && p[1] <= max_y;
    }
  };

  struct Collision {
    Handle body_a = INVALID_HANDLE;
    Handle body_b = INVALID_HANDLE;
    math::vec2 contact_points[2];
    float contact_depths[2];
    uint32_t num_contacts;
    math::vec2 normal_a_to_b = {0, 1};
  };

  struct ConvexCollider {
    std::array<math::vec2, MAX_VERTS_PER_CONVEX> verts;
    uint32_t num_verts = 0;

    bool operator==(const ConvexCollider &other) {
      if (num_verts != other.num_verts)
        return false;

      for (uint32_t i = 0; i < num_verts; i++) {
        if (!math::equal(verts[i], other.verts[i])) {
          return false; // found an unequal vertex
        }
      }

      return true; // all verts are same
    }
  };

  enum class BodyType : uint8_t {
    None,
    Dynamic,
    Static,
  };

  enum class RestitutionMode : uint8_t {
    Average,  // (a + b) / 2
    Minimum,  // min(a, b)
    Multiply, // a * b
    Maximum   // max(a, b)
  };

  struct PhysicsMaterial {
    float restitution = 0.0f;
    RestitutionMode restitutionMode = RestitutionMode::Average;
  };

  struct PhysicsBody {
    BodyType body_type = BodyType::None;
    Transform transform = {};

    // Collider
    Handle collider_handle = INVALID_HANDLE;

    // Visualization
    math::vec3 hsv_color = {0, 1, 1};

    // Physics
    math::vec2 velocity = {0, 0};
    float mass = 1.0f;
    Handle material_handle = INVALID_HANDLE;
  };

  struct Force {
    math::vec2 pos = {0, 0};
    float force = 0.0f;
    float decay_duration = 0.0f; // 0 == impulse
    float decay_fallof = 1.0f;   // how strogly the force decays
    float lifetime = 0.0f;
    bool should_remove = false;
  };

  Pool<PhysicsMaterial, MAX_MATERIALS> materials = {};
  Pool<ConvexCollider, MAX_COLLIDERS> convex_cols = {};
  Pool<PhysicsBody, MAX_BODIES> bodies = {};
  Pool<Force, MAX_FORCES> forces = {};
  std::array<Handle, MAX_FORCES> forces_scratch = {}; // for removal
  uint32_t num_forces_scratch = 0;

  struct Frame {
    struct BroadPhase {
      struct ColliderPair {
        Handle body_a = INVALID_HANDLE;
        uint32_t bbox_a_idx = 0;
        Handle body_b = INVALID_HANDLE;
        uint32_t bbox_b_idx = 0;
      };

      struct SweepAndSortBBoxAxisEndPoint {
        Handle body = INVALID_HANDLE;
        uint32_t bbox_idx = 0;
        float point = 0.0f;
        bool is_starting_point = false;
      };

      std::array<BBox, MAX_COLLIDERS> wspace_bboxes = {};
      uint32_t num_wspace_bboxes = 0;

      // Sort and Sweep
      std::array<SweepAndSortBBoxAxisEndPoint, 2 * MAX_COLLIDERS>
          bbox_end_points = {};
      uint32_t num_bbox_end_points = 0;

      // Starting end points
      std::array<SweepAndSortBBoxAxisEndPoint *, MAX_COLLIDERS> active_list =
          {};
      uint32_t num_active = 0;

      std::array<ColliderPair, MAX_SWEEP_PAIRS> sweep_collisions = {};
      uint32_t num_sweep_collisions = 0;

      std::array<ColliderPair, MAX_BROAD_PAIRS> broad_collisions = {};
      uint32_t num_broad_collisions = 0;

    } bphase;

    struct NarrowPhase {
      std::array<Collision, MAX_NARROW_PAIRS> narrow_collisions = {};
      uint32_t num_narrow_collisions = 0;
    } nphase;

    struct Stats {
      uint32_t max_sweep_pairs = 0;
      uint32_t max_broad_pairs = 0;
      uint32_t max_narrow_pairs = 0;
    } stats;
  } frame;
};

void set_regular_polygon_verts(Physics2D::ConvexCollider *c, float radius,
                               uint32_t sides);
math::vec2 transform_point(math::vec2 p, Physics2D::Transform t);

Handle create_physics_material(Physics2D *p,
                               const Physics2D::PhysicsMaterial m);
void destroy_physics_material(Physics2D *p, Handle h);

Physics2D::BBox get_world_bbox_convex(const Physics2D::ConvexCollider *c,
                                      Physics2D::Transform t);

struct PhysicsBodyCreateInfo {
  Physics2D::Transform transform = {};
  Physics2D::BodyType body_type = Physics2D::BodyType::None;
  Physics2D::ConvexCollider convex = {};
  Handle material = INVALID_HANDLE;
};
Handle create_body_2d(Physics2D *p, const PhysicsBodyCreateInfo *ci);
void destroy_body_2d(Physics2D *p, const Handle h);

struct ForceCreateInfo {
  math::vec2 pos = {0, 0};
  float force = 0.0f;
  float decay_duration = 0.0f; // 0 == impact
  float decay_fallof = 1.0f;
};
Handle add_global_force_2d(Physics2D *p, const ForceCreateInfo *ci);

void update_physics(Physics2D *p, float dt, float t);
