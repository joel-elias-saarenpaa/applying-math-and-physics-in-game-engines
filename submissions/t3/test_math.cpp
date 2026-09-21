#include "math/math.h"
#include "math/tests.h"

#include <vector>
#include <cfloat>

int main() {
	static const float FLT_ERROR = FLT_EPSILON;

	auto tests = {
		math::test_add({ 0, 0 }, { 0, 0 }, { 0, 0 }, FLT_ERROR),
		math::test_add({ 1, 1 }, { 1, 1 }, { 2, 2 }, FLT_ERROR),
		math::test_add({ FLT_MAX, 0 }, { 0, FLT_MAX }, { FLT_MAX, FLT_MAX }, FLT_ERROR),

		math::test_sub({ 0, 0 }, { 0, 0 }, { 0, 0 }, FLT_ERROR),
		math::test_sub({ 10, 10 }, { 5, 5 }, { 5, 5 }, FLT_ERROR),
		math::test_sub({ FLT_MAX, FLT_MAX }, { FLT_MAX, FLT_MAX }, { 0, 0 }, FLT_ERROR),

		math::test_mul({ 0, 0 }, 0, { 0, 0 }, FLT_ERROR),
		math::test_mul({ 1, 1 }, 5, { 5, 5 }, FLT_ERROR),
		math::test_mul({ 1, 0 }, FLT_MAX, { FLT_MAX, 0 }, FLT_ERROR),
	};

	bool all_passed = true;
	for (auto t : tests) {
		if (!t) {
			all_passed = false;
		}
	}

	printf("%s\n", all_passed ? "All tests passed!" : "Some tests failed!");

	return all_passed ? EXIT_SUCCESS : EXIT_FAILURE;
}