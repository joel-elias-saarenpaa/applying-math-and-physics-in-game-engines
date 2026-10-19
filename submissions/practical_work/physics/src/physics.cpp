#include "physics/physics.h"

void set_regular_polygon_verts(Physics2D::ConvexCollider *c, float radius,
	uint32_t sides) {
	assert(c);
	assert(radius > 0.0f);
	assert(sides >= 3);

	const float step = 2.0f * math::PI / static_cast<float>(sides);
	const float start = math::PI * 0.5f;

	for (uint32_t i = 0; i < sides; ++i) {
		const float a = start + static_cast<float>(i) * step;
		c->local_verts[i] = { radius * std::cos(a), radius * std::sin(a) };
	}
	c->num_local_verts = sides;
}

math::vec2 transform_point(math::vec2 p, Physics2D::Transform t) {
	const float c = std::cos(t.angle_rad);
	const float s = std::sin(t.angle_rad);

	const float scale = 1.0f;
	const float sx = scale * p[0];
	const float sy = scale * p[1];

	return { p[0] + c * sx - s * sy, p[1] + s * sx + c * sy };
}

static Physics2D::BBox calculate_local_bbox(Physics2D* p, Physics2D::ColliderType type, Handle h) {
	static const float inf = std::numeric_limits<float>::infinity();

	Physics2D::BBox bb = {};
	bb.a = math::vec(inf, inf);
	bb.b = math::vec(-inf, -inf);

	switch (type) {
	case Physics2D::ColliderType::Circle: {
		Physics2D::CircleCollider* circle = p->circle_cols.get_data(h);
		bb.a = math::vec(-circle->radius, -circle->radius);
		bb.b = math::vec(circle->radius, circle->radius);
		break;
	}
	case Physics2D::ColliderType::Convex: {
		Physics2D::ConvexCollider* convex = p->convex_cols.get_data(h);
		for (const math::vec2& v : convex->local_verts) {
			if (v[0] < bb.a[0])
				bb.a[0] = v[0];
			if (v[1] < bb.a[1])
				bb.a[1] = v[1];
			if (v[0] > bb.b[0])
				bb.b[0] = v[0];
			if (v[1] > bb.b[1])
				bb.b[1] = v[1];
		}
		break;
	}
	case Physics2D::ColliderType::None:
	default:
		break;
	}

	return bb;
}

static Handle get_or_create_circle_collider(Physics2D* p, const Physics2D::CircleCollider* rhs) {
	Handle h = p->circle_cols.get_where([&](Physics2D::CircleCollider& lhs) {
		return lhs == *rhs;
		});

	if (!h.valid()) {
		// Create circle col
		h = p->circle_cols.create_handle();
		Physics2D::CircleCollider* c = p->circle_cols.get_data(h);
		*c = *rhs; // store the data
	
		// Create local bbox for circle
		Handle bh = p->local_col_bboxes.create_handle();
		Physics2D::BBox* bb = p->local_col_bboxes.get_data(bh);
		*bb = calculate_local_bbox(p, Physics2D::ColliderType::Circle, h);
	}

	return h;
}

static Handle get_or_create_convex_collider(Physics2D* p, const Physics2D::ConvexCollider* rhs) {
	Handle h = p->convex_cols.get_where([&](Physics2D::ConvexCollider& lhs) {
		return lhs == *rhs;
		});

	if (!h.valid()) {
		// Create circle col
		h = p->convex_cols.create_handle();
		Physics2D::ConvexCollider* c = p->convex_cols.get_data(h);
		*c = *rhs; // store the data

		// Create local bbox for convex
		Handle bh = p->local_col_bboxes.create_handle();
		Physics2D::BBox* bb = p->local_col_bboxes.get_data(bh);
		*bb = calculate_local_bbox(p, Physics2D::ColliderType::Convex, h);
	}

	return h;
}

Handle create_body_2d(Physics2D* p, const PhysicsBodyCreateInfo* ci) {
	assert(p);
	assert(ci);

	Handle bh = p->bodies.create_handle();
	Physics2D::PhysicsBody* b = p->bodies.get_data(bh);

	// Create once and reuse colliders:
	// Fetches cached collider and bbox if those exist
	// This prevents the duplication of existing and
	// potentially large colliders (large lists of vertices)
	// and avoids recalculation of bboxes
	Handle ch = INVALID_HANDLE;
	switch (ci->type) {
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

	b->collider_type = ci->type;
	b->transform = ci->transform;
	b->collider_payload = ch;

	return bh;
}

void destroy_body_2d(Physics2D* p, Handle h) {
	assert(p);
	assert(h.valid());

	p->bodies.destroy_handle(h);

	// collider and its local bbox stay in memory, 
	// in case user creates a new body with the same properties,
	// so that those dont need to be recalculated and duplicated in memory
}
