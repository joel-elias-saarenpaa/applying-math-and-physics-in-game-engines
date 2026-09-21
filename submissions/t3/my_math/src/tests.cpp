#include "math/tests.h"

#include <cmath>

namespace math {

	namespace {
		template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
		static bool equal(const Array& lhs, const Array& rhs, T error) {
			assert(N > 0);

			for (unsigned int i = 0; i < N; i++) {
				if (abs(lhs[i] - rhs[i]) > error) {
					return false;
				}
			}
			return true;
		}

		template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
		static void print_array(const Array& array) {
			assert(N > 0);

			printf("{ ");
			for (unsigned int i = 0; i < N; i++) {
				printf("%f", array[i]);
				if (i < N - 1) {
					printf(", ");
				}
			}
			printf(" }");
		}

		static void print_test_result(bool passed) {
			printf("test %s\n\n", passed ? "passed" : "failed");
		}

		template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
		static bool test_add(const Array& lhs, const Array& rhs, const Array& expected, T error) {
			assert(N > 0);

			printf("test_add: \n");
			printf("lhs: ");
			print_array<N>(lhs);
			printf("\nrhs: ");
			print_array<N>(rhs);
			printf("\nexpected: ");
			print_array<N>(expected);
			printf("\n");

			Array result = add<N>(lhs, rhs);
			printf("result: ");
			print_array<N>(result);
			printf("\n");

			bool passed = equal<N>(result, expected, error);
			print_test_result(passed);

			return passed;
		}

		template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
		static bool test_sub(const Array& lhs, const Array& rhs, const Array& expected, T error) {
			assert(N > 0);

			printf("test_sub: \n");
			printf("lhs: ");
			print_array<N>(lhs);
			printf("\nrhs: ");
			print_array<N>(rhs);
			printf("\nexpected: ");
			print_array<N>(expected);
			printf("\n");

			Array result = sub<N>(lhs, rhs);
			printf("result: ");
			print_array<N>(result);
			printf("\n");

			bool passed = equal<N>(result, expected, error);
			print_test_result(passed);

			return passed;
		}

		template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
		static bool test_mul(const Array& vec, const T& scalar, const Array& expected, T error) {
			assert(N > 0);

			printf("test_mul: \n");
			printf("vec: ");
			print_array<N>(vec);
			printf("\nscalar: %f", scalar);
			printf("\nexpected: ");
			print_array<N>(expected);
			printf("\n");

			Array result = mul<N>(vec, scalar);
			printf("result: ");
			print_array<N>(result);
			printf("\n");

			bool passed = equal<N>(result, expected, error);
			print_test_result(passed);

			return passed;
		}
	}

	bool test_add(const vec2& lhs, const vec2& rhs, const vec2& expected, float error) {
		return test_add<2>(lhs, rhs, expected, error);
	}
	bool test_sub(const vec2& lhs, const vec2& rhs, const vec2& expected, float error) {
		return test_sub<2>(lhs, rhs, expected, error);
	}
	bool test_mul(const vec2& vec, float scalar, const vec2& expected, float error) {
		return test_mul<2>(vec, scalar, expected, error);
	}


}