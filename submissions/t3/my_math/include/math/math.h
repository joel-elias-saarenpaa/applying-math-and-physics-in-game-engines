#pragma once

#include <array>
#include <cassert>
#include <cfloat>
#include <cmath>
#include <random>
#include <string>

namespace math {

inline constexpr float PI = 3.14159265358979323846f;
inline constexpr float TAU = 2.0f * PI;
inline constexpr float HALF_PI = 0.5f * PI;
inline constexpr float QUARTER_PI = 0.25f * PI;
inline constexpr float INV_PI = 1.0f / PI;
inline constexpr float INV_TAU = 1.0f / TAU;

inline constexpr float DEG2RAD = PI / 180.0f;
inline constexpr float RAD2DEG = 180.0f / PI;

inline constexpr float EPSILON = 1e-6f;

struct vec2 {
  std::array<float, 2> data;
  vec2() : data{} {}
  vec2(float x, float y) : data{x, y} {}
  vec2(const std::array<float, 2> &arr) : data(arr) {}
  float &operator[](size_t i) { return data[i]; }
  const float &operator[](size_t i) const { return data[i]; }
  size_t size() const { return data.size(); }
};

inline vec2 vec(float x, float y) { return vec2(x, y); }

struct vec3 {
  std::array<float, 3> data;
  vec3() : data{} {}
  vec3(float x, float y, float z) : data{x, y, z} {}
  vec3(const std::array<float, 3> &arr) : data(arr) {}
  float &operator[](size_t i) { return data[i]; }
  const float &operator[](size_t i) const { return data[i]; }
  size_t size() const { return data.size(); }
};

inline vec3 vec(float x, float y, float z) { return vec3(x, y, z); }

struct vec4 {
  std::array<float, 4> data;
  vec4() : data{} {}
  vec4(float x, float y, float z, float w) : data{x, y, z, w} {}
  vec4(const std::array<float, 4> &arr) : data(arr) {}
  float &operator[](size_t i) { return data[i]; }
  const float &operator[](size_t i) const { return data[i]; }
  size_t size() const { return data.size(); }
};

inline vec4 vec(float x, float y, float z, float w) { return vec4(x, y, z, w); }

struct mat3 {
  std::array<vec3, 3> data;
  mat3() : data{} {}
  mat3(const vec3 &r0, const vec3 &r1, const vec3 &r2) : data{r0, r1, r2} {}
  mat3(const std::array<vec3, 3> &arr) : data(arr) {}
  vec3 &operator[](size_t i) { return data[i]; }
  const vec3 &operator[](size_t i) const { return data[i]; }
  size_t size() const { return data.size(); }
};

inline mat3 mat(const vec3 &r0, const vec3 &r1, const vec3 &r2) {
  return mat3(r0, r1, r2);
}

struct mat4 {
  std::array<vec4, 4> data;
  mat4() : data{} {}
  mat4(const vec4 &r0, const vec4 &r1, const vec4 &r2, const vec4 &r3)
      : data{r0, r1, r2, r3} {}
  mat4(const std::array<vec4, 4> &arr) : data(arr) {}
  vec4 &operator[](size_t i) { return data[i]; }
  const vec4 &operator[](size_t i) const { return data[i]; }
  size_t size() const { return data.size(); }
};

inline mat4 mat(const vec4 &r0, const vec4 &r1, const vec4 &r2,
                const vec4 &r3) {
  return mat4(r0, r1, r2, r3);
}

inline std::string vec_to_string(const auto &v) {
  std::string res = "(";
  for (size_t i = 0; i < v.size(); ++i) {
    res += std::to_string(v[i]);
    if ((i + 1) != v.size()) {
      res += " ";
    }
  }
  res += ")";
  return res;
}

inline std::string mat_to_string(const auto &m) {
  std::string res = "(";
  for (size_t i = 0; i < m.size(); ++i) {
    res += vec_to_string(m[i]);
    if ((i + 1) != m.size()) {
      res += " ";
    }
  }
  res += ")";
  return res;
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static bool equal(const Array &lhs, const Array &rhs, T error = FLT_EPSILON) {
  assert(N > 0);
  for (unsigned int i = 0; i < N; i++) {
    if (std::abs(lhs[i] - rhs[i]) > error) {
      return false;
    }
  }
  return true;
}
inline bool equal(const vec2 &lhs, const vec2 &rhs, float error = FLT_EPSILON) {
  return equal<2>(lhs.data, rhs.data, error);
}
inline bool equal(const vec3 &lhs, const vec3 &rhs, float error = FLT_EPSILON) {
  return equal<3>(lhs.data, rhs.data, error);
}
inline bool equal(const vec4 &lhs, const vec4 &rhs, float error = FLT_EPSILON) {
  return equal<4>(lhs.data, rhs.data, error);
}

template <typename T = float>
inline static bool equal(T a, T b, T error = FLT_EPSILON) {
  return std::fabs(a - b) <= error;
}

inline bool equal(const mat3 &a, const mat3 &b, float eps = FLT_EPSILON) {
  return equal(a[0], b[0], eps) && equal(a[1], b[1], eps) &&
         equal(a[2], b[2], eps);
}

inline bool equal(const mat4 &a, const mat4 &b, float eps = FLT_EPSILON) {
  return equal(a[0], b[0], eps) && equal(a[1], b[1], eps) &&
         equal(a[2], b[2], eps) && equal(a[3], b[3], eps);
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static void print_array(const Array &array) {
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

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static Array normalize(const Array &vec) {
  assert(N > 0);

  T norm = T(0);
  for (unsigned int i = 0; i < N; ++i) {
    norm += vec[i] * vec[i];
  }
  norm = std::sqrt(norm);

  Array result = {};

  if (norm == T(0)) {
    return vec;
  }

  for (unsigned int i = 0; i < N; ++i) {
    result[i] = vec[i] / norm;
  }

  return result;
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static Array add(const Array &lhs, const Array &rhs) {
  assert(N > 0);
  Array result = {};
  for (unsigned int i = 0; i < N; i++) {
    result[i] = lhs[i] + rhs[i];
  }
  return result;
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static Array sub(const Array &lhs, const Array &rhs) {
  assert(N > 0);
  Array result = {};
  for (unsigned int i = 0; i < N; i++) {
    result[i] = lhs[i] - rhs[i];
  }
  return result;
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static Array mul(const Array &lhs, const float &scalar) {
  assert(N > 0);
  Array result = {};
  for (unsigned int i = 0; i < N; i++) {
    result[i] = lhs[i] * scalar;
  }
  return result;
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static Array div(const Array &lhs, const T &scalar) {
  assert(N > 0);
  assert(scalar != 0);
  assert(std::abs(scalar) > T{});
  Array result = {};
  for (unsigned int i = 0; i < N; i++) {
    result[i] = lhs[i] / scalar;
  }
  return result;
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static T dot(const Array &lhs, const Array &rhs) {
  assert(N > 0);
  T result = {};
  for (unsigned int i = 0; i < N; i++) {
    result += lhs[i] * rhs[i];
  }
  return result;
}

template <unsigned int N, typename T = float,
          typename Matrix = std::array<std::array<T, N>, N>>
static Matrix cofactor(const Matrix &m, T p, T q) {
  Matrix c = {};
  unsigned int i = 0, j = 0;
  for (unsigned int row = 0; row < N; row++) {
    for (unsigned int col = 0; col < N; col++) {
      if (row != p && col != q) {
        c[i][j++] = m[row][col];
        if (j == N - 1) {
          j = 0;
          i++;
        }
      }
    }
  }
  return c;
}

template <unsigned int N, typename T = float,
          typename Matrix = std::array<std::array<T, N>, N>>
static T determinant(const Matrix &m) {
  assert(N > 0);
  if (N == 1) {
    return m[0][0];
  }
  T result = 0;
  int sign = 1;
  for (unsigned int row = 0; row < N; row++) {
    const Matrix &c = cofactor<N>(m, 0, row);
    result += sign * m[0][row] * determinant<N - 1>(c);
    sign = -sign;
  }
  return result;
}

template <typename T = float, typename Array = std::array<T, 2>>
static T cross_2d(const Array &lhs, const Array &rhs) {
  return (lhs[0] * rhs[1]) - (lhs[1] * rhs[0]);
}

template <typename T = float, typename Array = std::array<T, 3>>
static Array cross_3d(const Array &lhs, const Array &rhs) {
  return {lhs[1] * rhs[2] - lhs[2] * rhs[1], lhs[2] * rhs[0] - lhs[0] * rhs[2],
          lhs[0] * rhs[1] - lhs[1] * rhs[0]};
}

template <unsigned int N, typename T = float, typename Array = std::array<T, N>>
static T length(const Array &array) {
  return std::sqrt(dot<N>(array, array));
}

std::mt19937 *rng();

template <typename T> T random_range(T lo, T hi) {
  if constexpr (std::is_floating_point_v<T>) {
    return std::uniform_real_distribution<T>(lo, hi)(*rng());
  } else {
    static_assert(std::is_integral_v<T>,
                  "random_range requires an integer or floating-point type");
    return std::uniform_int_distribution<T>(lo, hi)(*rng());
  }
}

template <typename t = float>
bool random_chance(t p, std::mt19937 *_rng = rng()) {
  return std::uniform_real_distribution<t>(0.0f, 1.0f)(_rng) < p;
}

vec2 add(const vec2 &lhs, const vec2 &rhs);
vec2 sub(const vec2 &lhs, const vec2 &rhs);
vec2 mul(float lhs, const vec2 &rhs);
vec2 mul(const vec2 &lhs, float rhs);
vec2 div(const vec2 &lhs, float rhs);
vec2 normalize(const vec2 &vec);
float dot(const vec2 &lhs, const vec2 &rhs);
float cross(const vec2 &lhs, const vec2 &rhs);
float length(const vec2 &vec);

vec2 operator-(const vec2 &v);
vec2 operator+(const vec2 &lhs, const vec2 &rhs);
vec2 operator-(const vec2 &lhs, const vec2 &rhs);
vec2 operator*(float lhs, const vec2 &rhs);
vec2 operator*(const vec2 &lhs, float rhs);
vec2 operator/(const vec2 &lhs, float rhs);
vec2 &operator+=(vec2 &lhs, const vec2 &rhs);
vec2 &operator-=(vec2 &lhs, const vec2 &rhs);
vec2 &operator*=(vec2 &lhs, float rhs);
vec2 &operator/=(vec2 &lhs, float rhs);

vec3 add(const vec3 &lhs, const vec3 &rhs);
vec3 sub(const vec3 &lhs, const vec3 &rhs);
vec3 mul(float lhs, const vec3 &rhs);
vec3 mul(const vec3 &lhs, float rhs);
vec3 div(const vec3 &lhs, float rhs);
vec3 normalize(const vec3 &vec);
float dot(const vec3 &lhs, const vec3 &rhs);
vec3 cross(const vec3 &lhs, const vec3 &rhs);
float length(const vec3 &vec);

vec3 operator-(const vec3 &v);
vec3 operator+(const vec3 &lhs, const vec3 &rhs);
vec3 operator-(const vec3 &lhs, const vec3 &rhs);
vec3 operator*(float lhs, const vec3 &rhs);
vec3 operator*(const vec3 &lhs, float rhs);
vec3 operator/(const vec3 &lhs, float rhs);
vec3 &operator+=(vec3 &lhs, const vec3 &rhs);
vec3 &operator-=(vec3 &lhs, const vec3 &rhs);
vec3 &operator*=(vec3 &lhs, float rhs);
vec3 &operator/=(vec3 &lhs, float rhs);

vec4 add(const vec4 &lhs, const vec4 &rhs);
vec4 sub(const vec4 &lhs, const vec4 &rhs);
vec4 mul(float lhs, const vec4 &rhs);
vec4 mul(const vec4 &lhs, float rhs);
vec4 div(const vec4 &lhs, float rhs);
float dot(const vec4 &lhs, const vec4 &rhs);
float length(const vec4 &vec);

vec4 operator-(const vec4 &v);
vec4 operator+(const vec4 &lhs, const vec4 &rhs);
vec4 operator-(const vec4 &lhs, const vec4 &rhs);
vec4 operator*(float lhs, const vec4 &rhs);
vec4 operator*(const vec4 &lhs, float rhs);
vec4 operator/(const vec4 &lhs, float rhs);
vec4 &operator+=(vec4 &lhs, const vec4 &rhs);
vec4 &operator-=(vec4 &lhs, const vec4 &rhs);
vec4 &operator*=(vec4 &lhs, float rhs);
vec4 &operator/=(vec4 &lhs, float rhs);

float det(const mat3 &mat);
mat3 transpose(const mat3 &mat);
mat3 inverse(const mat3 &mat);
mat3 mul(const mat3 &lhs, const mat3 &rhs);
vec2 mul(const mat3 &lhs, const vec2 &rhs);
vec3 mul(const mat3 &lhs, const vec3 &rhs);
mat3 scaling(const vec2 &scale);
mat3 translation(const vec2 &position);
mat3 rotation(float radians);

mat3 operator*(const mat3 &lhs, const mat3 &rhs);
vec2 operator*(const mat3 &lhs, const vec2 &rhs);
vec3 operator*(const mat3 &lhs, const vec3 &rhs);
mat3 &operator*=(mat3 &lhs, const mat3 &rhs);

float det(const mat4 &mat);
mat4 transpose(const mat4 &mat);
mat4 inverse(const mat4 &mat);
mat4 mul(const mat4 &lhs, const mat4 &rhs);
vec3 mul(const mat4 &lhs, const vec3 &rhs);
vec4 mul(const mat4 &lhs, const vec4 &rhs);
mat4 scaling(float uniformScale);
mat4 scaling(const vec3 &scale);
mat4 translation(const vec3 &position);
mat4 rotationX(float radians);
mat4 rotationY(float radians);
mat4 rotationZ(float radians);

mat4 operator*(const mat4 &lhs, const mat4 &rhs);
vec3 operator*(const mat4 &lhs, const vec3 &rhs);
vec4 operator*(const mat4 &lhs, const vec4 &rhs);
mat4 &operator*=(mat4 &lhs, const mat4 &rhs);

float degrees(float radians);
float radians(float degrees);

} // namespace math
