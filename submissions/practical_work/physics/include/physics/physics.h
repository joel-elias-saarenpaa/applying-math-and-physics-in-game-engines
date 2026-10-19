#pragma once

#include "math/math.h"

#include <cstdint>
#include <array>
#include <cassert>
#include <type_traits>

struct Handle {
	static constexpr uint32_t INVALID_INDEX = 0xFFFFFFFFu;

	uint32_t index = 0xFFFFFFFFu;
	uint32_t generation = 0;

	bool valid() const {
		return index != Handle::INVALID_INDEX;
	}

	bool operator==(const Handle& other) const {
		return index == other.index && generation == other.generation;
	}
};

static constexpr Handle INVALID_HANDLE = { Handle::INVALID_INDEX, 0 };

template<typename T, uint32_t MAX>
struct Pool {
	struct Slot {
		uint32_t dense_idx = Handle::INVALID_INDEX;
		uint32_t generation = 0;
		uint32_t next_free = Handle::INVALID_INDEX;
	};

	Pool() {
		for (uint32_t i = 0; i < MAX; ++i) {
			slots[i].next_free = (i + 1 < MAX) ? i + 1 : Handle::INVALID_INDEX;
		}
		free_head = MAX ? 0 : Handle::INVALID_INDEX;
		num_alive = 0;
	}

	std::array<Slot, MAX> slots = {};
	std::array<uint32_t, MAX> dense_to_slot = {};
	uint32_t free_head = Handle::INVALID_INDEX;

	std::array<T, MAX> data = {};
	uint32_t num_alive = 0;

	bool alive(Handle h) const {
		return h.valid() &&
			h.index < MAX &&
			slots[h.index].generation == h.generation &&
			slots[h.index].dense_idx != Handle::INVALID_INDEX;
	}

	uint32_t allocate_slot() {
		assert(free_head != Handle::INVALID_INDEX);
		uint32_t s = free_head;
		free_head = slots[s].next_free;
		return s;
	}

	void free_slot(uint32_t s) {
		assert(s != Handle::INVALID_INDEX);
		slots[s].next_free = free_head;
		free_head = s;
	}

	Handle create_handle() {
		assert(num_alive < MAX);
		uint32_t slot = allocate_slot();
		assert(slot != Handle::INVALID_INDEX);

		uint32_t dense_idx = num_alive++;
		slots[slot].dense_idx = dense_idx;
		dense_to_slot[dense_idx] = slot;

		return Handle{ slot, slots[slot].generation };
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

		slots[s].dense_idx = Handle::INVALID_INDEX;
		slots[s].generation++;
		free_slot(s);

		num_alive--;
	}

	T* get_data(Handle h) {
		assert(alive(h));
		uint32_t dense_idx = slots[h.index].dense_idx;
		return &data[dense_idx];
	}

	const T* get_data(Handle h) const {
		assert(alive(h));
		uint32_t dense_idx = slots[h.index].dense_idx;
		return &data[dense_idx];
	}

	// Supports both "f(item)" and "f(handle, item)" signatures
	template<typename F>
	void for_each(F&& f) {
		for (uint32_t i = 0; i < num_alive; ++i) {
			uint32_t slot = dense_to_slot[i];
			Handle h{ slot, slots[slot].generation };

			// f(handle, item)
			if constexpr (std::is_invocable_v<F, Handle, T&>) {
				f(h, data[i]);
			}
			// f(item)
			else {
				f(data[i]);
			}
		}
	}

	// Supports both "bool f(item)" and "bool f(handle, item)" signatures
	template<typename F>
	Handle get_where(F&& f) {
		for (uint32_t i = 0; i < num_alive; ++i) {
			uint32_t slot = dense_to_slot[i];
			Handle h{ slot, slots[slot].generation };

			// bool f(handle, item)
			if constexpr (std::is_invocable_v<F, Handle, T&>) {
				if (f(h, data[i])) return h;
			}
			// bool f(item)
			else {
				if (f(data[i])) return h;
			}
		}
		return INVALID_HANDLE;
	}
};

struct Physics2D {
	static constexpr uint32_t MAX_VERTS_PER_CONVEX = 32;
	static constexpr uint32_t MAX_BODIES = 64;
	static constexpr uint32_t MAX_COLLIDERS = MAX_BODIES;

	struct Transform {
		math::vec2 pos;
		float angle_rad;
	};

	struct BBox {
		math::vec2 a;
		math::vec2 b;
	};

	struct CircleCollider {
		float radius;

		bool operator==(const CircleCollider& other) {
			return math::equal(radius, other.radius);
		}
	};

	struct ConvexCollider {
		std::array<math::vec2, MAX_VERTS_PER_CONVEX> local_verts;
		uint32_t num_local_verts = 0;

		bool operator==(const ConvexCollider& other) {
			if (num_local_verts != other.num_local_verts) 
				return false;

			for (uint32_t i = 0; i < num_local_verts; i++) {
				if (!math::equal(local_verts[i], other.local_verts[i])) {
					return false; // found an unequal vertex
				}
			}

			return true; // all verts are same
		}
	};

	enum ColliderType {
		None,
		Circle,
		Convex,
	};

	struct PhysicsBody {
		Transform transform;
		ColliderType collider_type;
		Handle collider_payload;
	};

	Pool<BBox, MAX_COLLIDERS> local_col_bboxes = {};
	Pool<CircleCollider, MAX_COLLIDERS> circle_cols = {};
	Pool<ConvexCollider, MAX_COLLIDERS> convex_cols = {};
	Pool<PhysicsBody, MAX_BODIES> bodies = {};
};

struct PhysicsBodyCreateInfo {
	Physics2D::Transform transform;
	Physics2D::ColliderType type;
	Physics2D::CircleCollider circle;
	Physics2D::ConvexCollider convex;
};

void set_regular_polygon_verts(Physics2D::ConvexCollider* c, float radius,
	uint32_t sides);
math::vec2 transform_point(math::vec2 p, Physics2D::Transform t);

Handle create_body_2d(Physics2D* p, const PhysicsBodyCreateInfo* ci);
void destroy_body_2d(Physics2D* p, const Handle h);