#pragma once

#include "math/math.h"

namespace math {

	bool test_add(const vec2& lhs, const vec2& rhs, const vec2& expected, float error = FLT_EPSILON);
	bool test_sub(const vec2& lhs, const vec2& rhs, const vec2& expected, float error = FLT_EPSILON);
	bool test_mul(const vec2& vec, float scalar, const vec2& expected, float error);

}