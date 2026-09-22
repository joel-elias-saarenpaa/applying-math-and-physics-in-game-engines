#include "math/math.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

static bool all_passed = true;

#define RUN_GROUP(name) printf("\n%s\n", name)

#define RUN_TEST(desc, ...)                                                    \
  do {                                                                         \
    bool _passed = (__VA_ARGS__);                                              \
    printf("[%s] %s:\n       %s\n", _passed ? "PASS" : "FAIL", desc,           \
           #__VA_ARGS__);                                                      \
    all_passed = all_passed && _passed;                                        \
  } while (0)

static void run_vec2_tests() {
  RUN_GROUP("Vector 2");

  RUN_TEST("length of a 3-4-5 triple",
           math::equal(math::length(math::vec2(3.f, 4.f)), 5.f));
  RUN_TEST("length with a negative first component",
           math::equal(math::length(math::vec2(-3.f, 4.f)), 5.f));
  RUN_TEST("length with both components negative",
           math::equal(math::length(math::vec2(-3.f, -4.f)), 5.f));
  RUN_TEST("length of a 5-12-13 triple",
           math::equal(math::length(math::vec2(5.f, 12.f)), 13.f));
  RUN_TEST("length of the zero vector",
           math::equal(math::length(math::vec2(0.f, 0.f)), 0.f));
  RUN_TEST("length of a unit diagonal is sqrt of two",
           math::equal(math::length(math::vec2(1.f, 1.f)), std::sqrt(2.f)));

  RUN_TEST("adding two zero vectors",
           math::equal(math::vec2(0.f, 0.f) + math::vec2(0.f, 0.f),
                       math::vec2(0.f, 0.f)));
  RUN_TEST("scaling the zero vector",
           math::equal(math::vec2(0.f, 0.f) * 1000.f, math::vec2(0.f, 0.f)));

  RUN_TEST(
      "dot of orthogonal basis vectors is zero",
      math::equal(math::dot(math::vec2(1.f, 0.f), math::vec2(0.f, 1.f)), 0.f));
  RUN_TEST(
      "dot of a vector and its perpendicular is zero",
      math::equal(math::dot(math::vec2(3.f, 4.f), math::vec2(-4.f, 3.f)), 0.f));

  RUN_TEST("cross of parallel vectors is zero",
           math::equal(math::cross(math::vec2(3.f, 4.f), math::vec2(6.f, 8.f)),
                       0.f));
  RUN_TEST("cross of anti-parallel vectors is zero",
           math::equal(
               math::cross(math::vec2(1.f, 2.f), math::vec2(-2.f, -4.f)), 0.f));
  RUN_TEST(
      "cross product anti-commutativity",
      math::equal(math::cross(math::vec2(1.f, 2.f), math::vec2(3.f, 4.f)),
                  -math::cross(math::vec2(3.f, 4.f), math::vec2(1.f, 2.f))));

  RUN_TEST("addition is commutative with mixed signs",
           math::equal(math::vec2(1.5f, -2.5f) + math::vec2(3.f, 4.f),
                       math::vec2(3.f, 4.f) + math::vec2(1.5f, -2.5f)));

  RUN_TEST("scaling exact at large magnitudes",
           math::equal(math::vec2(1024.f, 2048.f) * 1024.f,
                       math::vec2(1048576.f, 2097152.f)));

  RUN_TEST("multiplying by a negative scalar",
           math::equal(math::vec2(1.f, -2.f) * -3.f, math::vec2(-3.f, 6.f)));
  RUN_TEST("negative scalar on the left",
           math::equal(-3.f * math::vec2(1.f, -2.f), math::vec2(-3.f, 6.f)));

  RUN_TEST("division by a power of two is exact",
           math::equal(math::vec2(1.f, 2.f) / 4.f, math::vec2(0.25f, 0.5f)));

  RUN_TEST("subtracting a large value from itself gives zero",
           math::equal(math::vec2(1e10f, 2e10f) - math::vec2(1e10f, 2e10f),
                       math::vec2(0.f, 0.f)));
  RUN_TEST(
      "scaling a large mixed sign vector",
      math::equal(math::vec2(1e10f, -1e10f) * 2.f, math::vec2(2e10f, -2e10f)));
}

static void run_vec3_tests() {
  RUN_GROUP("Vector 3");

  RUN_TEST("length of a 2-3-6 triple",
           math::equal(math::length(math::vec3(2.f, 3.f, 6.f)), 7.f));
  RUN_TEST("length of a 2-3-6 triple with mixed signs",
           math::equal(math::length(math::vec3(-2.f, 3.f, -6.f)), 7.f));
  RUN_TEST("length of a 1-2-2 triple",
           math::equal(math::length(math::vec3(1.f, 2.f, 2.f)), 3.f));

  RUN_TEST("length of the zero vector",
           math::equal(math::length(math::vec3(0.f, 0.f, 0.f)), 0.f));
  RUN_TEST("length of the x basis vector",
           math::equal(math::length(math::vec3(1.f, 0.f, 0.f)), 1.f));
  RUN_TEST("length of the y basis vector",
           math::equal(math::length(math::vec3(0.f, 1.f, 0.f)), 1.f));
  RUN_TEST("length of the z basis vector",
           math::equal(math::length(math::vec3(0.f, 0.f, 1.f)), 1.f));

  RUN_TEST("x cross y gives z",
           math::equal(math::cross(math::vec3(1.f, 0.f, 0.f),
                                   math::vec3(0.f, 1.f, 0.f)),
                       math::vec3(0.f, 0.f, 1.f)));
  RUN_TEST("y cross z gives x",
           math::equal(math::cross(math::vec3(0.f, 1.f, 0.f),
                                   math::vec3(0.f, 0.f, 1.f)),
                       math::vec3(1.f, 0.f, 0.f)));
  RUN_TEST("z cross x gives y",
           math::equal(math::cross(math::vec3(0.f, 0.f, 1.f),
                                   math::vec3(1.f, 0.f, 0.f)),
                       math::vec3(0.f, 1.f, 0.f)));

  RUN_TEST(
      "cross product anti-commutativity",
      math::equal(
          math::cross(math::vec3(1.f, 2.f, 3.f), math::vec3(4.f, 5.f, 6.f)),
          -math::cross(math::vec3(4.f, 5.f, 6.f), math::vec3(1.f, 2.f, 3.f))));

  RUN_TEST("cross of parallel vectors is zero",
           math::equal(math::cross(math::vec3(1.f, 2.f, 3.f),
                                   math::vec3(2.f, 4.f, 6.f)),
                       math::vec3(0.f, 0.f, 0.f)));

  RUN_TEST("dot of orthogonal basis vectors is zero",
           math::equal(
               math::dot(math::vec3(1.f, 0.f, 0.f), math::vec3(0.f, 1.f, 0.f)),
               0.f));
  RUN_TEST("dot of perpendicular mixed vectors is zero",
           math::equal(
               math::dot(math::vec3(1.f, 1.f, 1.f), math::vec3(1.f, -1.f, 0.f)),
               0.f));

  {
    math::vec3 a(1.f, 2.f, 3.f);
    math::vec3 b(4.f, 5.f, 6.f);
    RUN_TEST("cross product is perpendicular to the first operand",
             math::equal(math::dot(math::cross(a, b), a), 0.f));
    RUN_TEST("cross product is perpendicular to the second operand",
             math::equal(math::dot(math::cross(a, b), b), 0.f));
  }

  RUN_TEST("cross of basis vectors has unit length",
           math::equal(math::length(math::cross(math::vec3(1.f, 0.f, 0.f),
                                                math::vec3(0.f, 1.f, 0.f))),
                       1.f));

  RUN_TEST("dot with itself equals length squared",
           math::equal(
               math::dot(math::vec3(1.f, 2.f, 2.f), math::vec3(1.f, 2.f, 2.f)),
               9.f));

  RUN_TEST("subtracting a large value from itself gives zero",
           math::equal(math::vec3(1e10f, 2e10f, 3e10f) -
                           math::vec3(1e10f, 2e10f, 3e10f),
                       math::vec3(0.f, 0.f, 0.f)));

  RUN_TEST("adding opposites gives zero",
           math::equal(math::vec3(-1.f, -2.f, -3.f) + math::vec3(1.f, 2.f, 3.f),
                       math::vec3(0.f, 0.f, 0.f)));

  RUN_TEST("division by a power of two is exact",
           math::equal(math::vec3(1.f, 2.f, 3.f) / 8.f,
                       math::vec3(0.125f, 0.25f, 0.375f)));
}

static void run_vec4_tests() {
  RUN_GROUP("Vector 4");

  RUN_TEST("length of a 1-2-2-4 vector",
           math::equal(math::length(math::vec4(1.f, 2.f, 2.f, 4.f)), 5.f));

  RUN_TEST("length of the zero vector",
           math::equal(math::length(math::vec4(0.f, 0.f, 0.f, 0.f)), 0.f));
  RUN_TEST("length of the x basis vector",
           math::equal(math::length(math::vec4(1.f, 0.f, 0.f, 0.f)), 1.f));
  RUN_TEST("length of the y basis vector",
           math::equal(math::length(math::vec4(0.f, 1.f, 0.f, 0.f)), 1.f));
  RUN_TEST("length of the z basis vector",
           math::equal(math::length(math::vec4(0.f, 0.f, 1.f, 0.f)), 1.f));
  RUN_TEST("length of the w basis vector",
           math::equal(math::length(math::vec4(0.f, 0.f, 0.f, 1.f)), 1.f));

  RUN_TEST("dot of orthogonal basis vectors is zero",
           math::equal(math::dot(math::vec4(1.f, 0.f, 0.f, 0.f),
                                 math::vec4(0.f, 1.f, 0.f, 0.f)),
                       0.f));

  RUN_TEST("dot with itself equals length squared",
           math::equal(math::dot(math::vec4(1.f, 2.f, 3.f, 4.f),
                                 math::vec4(1.f, 2.f, 3.f, 4.f)),
                       30.f));

  RUN_TEST("division by a power of two is exact",
           math::equal(math::vec4(1.f, 2.f, 3.f, 4.f) / 8.f,
                       math::vec4(0.125f, 0.25f, 0.375f, 0.5f)));

  RUN_TEST("adding opposites gives zero",
           math::equal(math::vec4(-1.f, 2.f, -3.f, 4.f) +
                           math::vec4(1.f, -2.f, 3.f, -4.f),
                       math::vec4(0.f, 0.f, 0.f, 0.f)));

  RUN_TEST("scaling a large value stays in range",
           math::equal(math::vec4(1e10f, 1e10f, 1e10f, 1e10f) * 2.f,
                       math::vec4(2e10f, 2e10f, 2e10f, 2e10f)));
}

static void run_mat3_tests() {
  RUN_GROUP("Matrix 3");

  math::mat3 I = math::mat(math::vec3(1.f, 0.f, 0.f), math::vec3(0.f, 1.f, 0.f),
                           math::vec3(0.f, 0.f, 1.f));

  RUN_TEST("determinant of identity is one", math::equal(math::det(I), 1.f));
  RUN_TEST("determinant of a 2 by 3 scaling matrix is six",
           math::equal(math::det(math::scaling(math::vec2(2.f, 3.f))), 6.f));
  RUN_TEST("determinant of a rotation is one",
           math::equal(math::det(math::rotation(0.7f)), 1.f, 1e-5f));

  math::mat3 A = math::mat(math::vec3(1.f, 2.f, 3.f), math::vec3(4.f, 5.f, 6.f),
                           math::vec3(7.f, 8.f, 10.f));

  RUN_TEST("determinant of a general matrix",
           math::equal(math::det(A), -3.f, 1e-4f));

  RUN_TEST(
      "transpose swaps rows and columns",
      math::equal(math::transpose(A), math::mat(math::vec3(1.f, 4.f, 7.f),
                                                math::vec3(2.f, 5.f, 8.f),
                                                math::vec3(3.f, 6.f, 10.f))));

  RUN_TEST("inverse of identity is identity", math::equal(math::inverse(I), I));
  RUN_TEST("inverse times original is identity",
           math::equal(math::inverse(A) * A, I, 1e-4f));
  RUN_TEST("original times inverse is identity",
           math::equal(A * math::inverse(A), I, 1e-4f));
  RUN_TEST("inverse of a rotation equals its transpose",
           math::equal(math::inverse(math::rotation(0.7f)),
                       math::transpose(math::rotation(0.7f)), 1e-5f));

  RUN_TEST("identity times A equals A", math::equal(I * A, A));
  RUN_TEST("A times identity equals A", math::equal(A * I, A));
  RUN_TEST("matrix product matches manual computation",
           math::equal(A * A,
                       math::mat(math::vec3(30.f, 36.f, 45.f),
                                 math::vec3(66.f, 81.f, 102.f),
                                 math::vec3(109.f, 134.f, 169.f)),
                       1e-3f));

  RUN_TEST(
      "identity maps a vec3 to itself",
      math::equal(I * math::vec3(1.f, 2.f, 3.f), math::vec3(1.f, 2.f, 3.f)));
  RUN_TEST("scaling matrix scales a vec3",
           math::equal(math::scaling(math::vec2(2.f, 3.f)) *
                           math::vec3(4.f, 5.f, 1.f),
                       math::vec3(8.f, 15.f, 1.f)));

  RUN_TEST("identity maps a vec2 point to itself",
           math::equal(I * math::vec2(1.f, 2.f), math::vec2(1.f, 2.f)));
  RUN_TEST("translation moves a vec2 point",
           math::equal(math::translation(math::vec2(3.f, 4.f)) *
                           math::vec2(1.f, 2.f),
                       math::vec2(4.f, 6.f)));

  const float half_pi = 3.14159265358979323846f / 2.f;
  RUN_TEST("rotation by 90 degrees maps x to y",
           math::equal(math::rotation(half_pi) * math::vec2(1.f, 0.f),
                       math::vec2(0.f, 1.f), 1e-5f));
  RUN_TEST("rotation by 180 degrees maps x to negative x",
           math::equal(math::rotation(2.f * half_pi) * math::vec2(1.f, 0.f),
                       math::vec2(-1.f, 0.f), 1e-5f));
}

static void run_mat4_tests() {
  RUN_GROUP("Matrix 4");

  math::mat4 I =
      math::mat(math::vec4(1.f, 0.f, 0.f, 0.f), math::vec4(0.f, 1.f, 0.f, 0.f),
                math::vec4(0.f, 0.f, 1.f, 0.f), math::vec4(0.f, 0.f, 0.f, 1.f));

  RUN_TEST("determinant of identity is one", math::equal(math::det(I), 1.f));
  RUN_TEST("determinant of uniform scaling 2 is eight",
           math::equal(math::det(math::scaling(2.f)), 8.f));
  RUN_TEST(
      "determinant of non-uniform scaling 2 3 4 is 24",
      math::equal(math::det(math::scaling(math::vec3(2.f, 3.f, 4.f))), 24.f));
  RUN_TEST("determinant of a rotation is one",
           math::equal(math::det(math::rotationX(0.7f)), 1.f, 1e-4f));

  math::mat4 A = math::mat(
      math::vec4(1.f, 2.f, 3.f, 4.f), math::vec4(5.f, 6.f, 7.f, 8.f),
      math::vec4(9.f, 10.f, 11.f, 12.f), math::vec4(13.f, 14.f, 15.f, 16.f));

  RUN_TEST("transpose swaps rows and columns",
           math::equal(math::transpose(A),
                       math::mat(math::vec4(1.f, 5.f, 9.f, 13.f),
                                 math::vec4(2.f, 6.f, 10.f, 14.f),
                                 math::vec4(3.f, 7.f, 11.f, 15.f),
                                 math::vec4(4.f, 8.f, 12.f, 16.f))));

  RUN_TEST("inverse of identity is identity", math::equal(math::inverse(I), I));
  RUN_TEST("inverse of a rotation equals its transpose",
           math::equal(math::inverse(math::rotationY(0.7f)),
                       math::transpose(math::rotationY(0.7f)), 1e-4f));
  RUN_TEST(
      "inverse of a translation negates the offset",
      math::equal(math::inverse(math::translation(math::vec3(1.f, 2.f, 3.f))),
                  math::translation(math::vec3(-1.f, -2.f, -3.f)), 1e-4f));

  {
    math::mat4 B = math::mat(
        math::vec4(1.f, 0.f, 2.f, 0.f), math::vec4(0.f, 3.f, 0.f, 1.f),
        math::vec4(2.f, 0.f, 1.f, 0.f), math::vec4(0.f, 1.f, 0.f, 2.f));
    RUN_TEST("inverse times original is identity",
             math::equal(math::inverse(B) * B, I, 1e-4f));
    RUN_TEST("original times inverse is identity",
             math::equal(B * math::inverse(B), I, 1e-4f));
  }

  RUN_TEST("identity times A equals A", math::equal(I * A, A));
  RUN_TEST("A times identity equals A", math::equal(A * I, A));

  RUN_TEST("identity maps a vec4 to itself",
           math::equal(I * math::vec4(1.f, 2.f, 3.f, 4.f),
                       math::vec4(1.f, 2.f, 3.f, 4.f)));
  RUN_TEST("uniform scaling on a vec4",
           math::equal(math::scaling(2.f) * math::vec4(1.f, 2.f, 3.f, 1.f),
                       math::vec4(2.f, 4.f, 6.f, 1.f)));
  RUN_TEST("non-uniform scaling on a vec4",
           math::equal(math::scaling(math::vec3(2.f, 3.f, 4.f)) *
                           math::vec4(1.f, 1.f, 1.f, 1.f),
                       math::vec4(2.f, 3.f, 4.f, 1.f)));

  RUN_TEST("translation moves a vec3 point",
           math::equal(math::translation(math::vec3(1.f, 2.f, 3.f)) *
                           math::vec3(10.f, 20.f, 30.f),
                       math::vec3(11.f, 22.f, 33.f)));

  const float half_pi = 3.14159265358979323846f / 2.f;
  RUN_TEST(
      "rotation X by 90 degrees maps y to z",
      math::equal(math::rotationX(half_pi) * math::vec4(0.f, 1.f, 0.f, 0.f),
                  math::vec4(0.f, 0.f, 1.f, 0.f), 1e-5f));
  RUN_TEST(
      "rotation Y by 90 degrees maps x to negative z",
      math::equal(math::rotationY(half_pi) * math::vec4(1.f, 0.f, 0.f, 0.f),
                  math::vec4(0.f, 0.f, -1.f, 0.f), 1e-5f));
  RUN_TEST(
      "rotation Z by 90 degrees maps x to y",
      math::equal(math::rotationZ(half_pi) * math::vec4(1.f, 0.f, 0.f, 0.f),
                  math::vec4(0.f, 1.f, 0.f, 0.f), 1e-5f));
}

static void run_angle_tests() {
  RUN_GROUP("Angle conversions");

  const float pi = 3.14159265358979323846f;

  RUN_TEST("degrees of zero radians is zero",
           math::equal(math::degrees(0.f), 0.f));
  RUN_TEST("degrees of pi radians is 180",
           math::equal(math::degrees(pi), 180.f, 1e-3f));
  RUN_TEST("degrees of half pi radians is 90",
           math::equal(math::degrees(pi / 2.f), 90.f, 1e-3f));

  RUN_TEST("radians of zero degrees is zero",
           math::equal(math::radians(0.f), 0.f));
  RUN_TEST("radians of 180 degrees is pi",
           math::equal(math::radians(180.f), pi, 1e-3f));
  RUN_TEST("radians of 90 degrees is half pi",
           math::equal(math::radians(90.f), pi / 2.f, 1e-3f));

  RUN_TEST("negative degrees convert to negative radians",
           math::equal(math::radians(-90.f), -pi / 2.f, 1e-3f));
  RUN_TEST("round trip through degrees and radians",
           math::equal(math::degrees(math::radians(45.f)), 45.f, 1e-3f));
}

int main() {
  printf("Running math tests...\n");

  run_vec2_tests();
  run_vec3_tests();
  run_vec4_tests();
  run_mat3_tests();
  run_mat4_tests();
  run_angle_tests();

  printf("\n%s\n", all_passed ? "All tests passed!" : "Some tests failed!");
  return all_passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
