#include "math/math.h"

namespace math {
	// Vector 2 operations:
	// addition
	vec2 add(const vec2& lhs, const vec2& rhs) {
		return add<2>(lhs, rhs);
	}
	// substraction
	vec2 sub(const vec2& lhs, const vec2& rhs) {
		return sub<2>(lhs, rhs);
	}
	// multiplication with scalar
	vec2 mul(float lhs, const vec2& rhs) {
		return mul<2>(rhs, lhs);
	}
	vec2 mul(const vec2& lhs, float rhs) {
		return mul<2>(lhs, rhs);
	}
	// division (by scalar)
	vec2 div(const vec2& lhs, float rhs) {
		return div<2>(lhs, rhs);
	}
	// dot product
	float dot(const vec2& lhs, const vec2& rhs) {
		return dot<2>(lhs, rhs);
	}
	// cross product
	float cross(const vec2& lhs, const vec2& rhs) {
		return cross_2d(lhs, rhs);
	}
	// vector length.
	float length(const vec2& vec) {
		return length<2>(vec);
	}

	// Vector 3 operations:
	// addition
	vec3 add(const vec3& lhs, const vec3& rhs) {
		return add<3>(lhs, rhs);
	}
	// substraction, multiplication with scalar, division(by scalar), dot product, cross product and vector length.
	vec3 sub(const vec3& lhs, const vec3& rhs) {
		return sub<3>(lhs, rhs);
	}
	// multiplication with scalar
	vec3 mul(float lhs, const vec3& rhs) {
		return mul<3>(rhs, lhs);
	}
	vec3 mul(const vec3& lhs, float rhs) {
		return mul<3>(lhs, rhs);
	}
	// division (by scalar)
	vec3 div(const vec3& lhs, float rhs) {
		return div<3>(lhs, rhs);
	}
	// dot product
	float dot(const vec3& lhs, const vec3& rhs) {
		return dot<3>(lhs, rhs);
	}
	// cross product
	vec3 cross(const vec3& lhs, const vec3& rhs) {
		return cross_3d(lhs, rhs);
	}
	// vector length.
	float length(const vec3& vec) {
		return length<3>(vec);
	}

	// Vector 4 operations:
	// addition
	vec4 add(const vec4& lhs, const vec4& rhs) {
		return add<4>(lhs, rhs);
	}
	// substraction
	vec4 sub(const vec4& lhs, const vec4& rhs) {
		return sub<4>(lhs, rhs);
	}
	// multiplication with scalar
	vec4 mul(float lhs, const vec4& rhs) {
		return mul<4>(rhs, lhs);
	}
	vec4 mul(const vec4& lhs, float rhs) {
		return mul<4>(lhs, rhs);
	}
	// division (by scalar)
	vec4 div(const vec4& lhs, float rhs) {
		return div<4>(lhs, rhs);
	}
	// dot product
	float dot(const vec4& lhs, const vec4& rhs) {
		return dot<4>(lhs, rhs);
	}
	// vector length.
	float length(const vec4& vec) {
		return length<4>(vec);
	}

}