#include "math/math.h"

namespace math {

std::mt19937 *rng() {
  static std::mt19937 gen(std::random_device{}());
  return &gen;
}

vec2 add(const vec2 &lhs, const vec2 &rhs) { return add<2>(lhs, rhs); }
vec2 sub(const vec2 &lhs, const vec2 &rhs) { return sub<2>(lhs, rhs); }
vec2 mul(float lhs, const vec2 &rhs) { return mul<2>(rhs, lhs); }
vec2 mul(const vec2 &lhs, float rhs) { return mul<2>(lhs, rhs); }
vec2 div(const vec2 &lhs, float rhs) { return div<2>(lhs, rhs); }
vec2 normalize(const vec2 &vec) { return normalize<2>(vec); }
float dot(const vec2 &lhs, const vec2 &rhs) { return dot<2>(lhs, rhs); }
float cross(const vec2 &lhs, const vec2 &rhs) { return cross_2d(lhs, rhs); }
float length(const vec2 &vec) { return length<2>(vec); }

vec3 add(const vec3 &lhs, const vec3 &rhs) { return add<3>(lhs, rhs); }
vec3 sub(const vec3 &lhs, const vec3 &rhs) { return sub<3>(lhs, rhs); }
vec3 mul(float lhs, const vec3 &rhs) { return mul<3>(rhs, lhs); }
vec3 mul(const vec3 &lhs, float rhs) { return mul<3>(lhs, rhs); }
vec3 div(const vec3 &lhs, float rhs) { return div<3>(lhs, rhs); }
vec3 normalize(const vec3 &vec) { return normalize<3>(vec); }
float dot(const vec3 &lhs, const vec3 &rhs) { return dot<3>(lhs, rhs); }
vec3 cross(const vec3 &lhs, const vec3 &rhs) { return cross_3d(lhs, rhs); }
float length(const vec3 &vec) { return length<3>(vec); }

vec4 add(const vec4 &lhs, const vec4 &rhs) { return add<4>(lhs, rhs); }
vec4 sub(const vec4 &lhs, const vec4 &rhs) { return sub<4>(lhs, rhs); }
vec4 mul(float lhs, const vec4 &rhs) { return mul<4>(rhs, lhs); }
vec4 mul(const vec4 &lhs, float rhs) { return mul<4>(lhs, rhs); }
vec4 div(const vec4 &lhs, float rhs) { return div<4>(lhs, rhs); }
float dot(const vec4 &lhs, const vec4 &rhs) { return dot<4>(lhs, rhs); }
float length(const vec4 &vec) { return length<4>(vec); }

vec2 operator-(const vec2 &v) { return mul(v, -1.f); }
vec2 operator+(const vec2 &lhs, const vec2 &rhs) { return add(lhs, rhs); }
vec2 operator-(const vec2 &lhs, const vec2 &rhs) { return sub(lhs, rhs); }
vec2 operator*(float lhs, const vec2 &rhs) { return mul(lhs, rhs); }
vec2 operator*(const vec2 &lhs, float rhs) { return mul(lhs, rhs); }
vec2 operator/(const vec2 &lhs, float rhs) { return div(lhs, rhs); }
vec2 &operator+=(vec2 &lhs, const vec2 &rhs) {
  lhs = add(lhs, rhs);
  return lhs;
}
vec2 &operator-=(vec2 &lhs, const vec2 &rhs) {
  lhs = sub(lhs, rhs);
  return lhs;
}
vec2 &operator*=(vec2 &lhs, float rhs) {
  lhs = mul(lhs, rhs);
  return lhs;
}
vec2 &operator/=(vec2 &lhs, float rhs) {
  lhs = div(lhs, rhs);
  return lhs;
}

vec3 operator-(const vec3 &v) { return mul(v, -1.f); }
vec3 operator+(const vec3 &lhs, const vec3 &rhs) { return add(lhs, rhs); }
vec3 operator-(const vec3 &lhs, const vec3 &rhs) { return sub(lhs, rhs); }
vec3 operator*(float lhs, const vec3 &rhs) { return mul(lhs, rhs); }
vec3 operator*(const vec3 &lhs, float rhs) { return mul(lhs, rhs); }
vec3 operator/(const vec3 &lhs, float rhs) { return div(lhs, rhs); }
vec3 &operator+=(vec3 &lhs, const vec3 &rhs) {
  lhs = add(lhs, rhs);
  return lhs;
}
vec3 &operator-=(vec3 &lhs, const vec3 &rhs) {
  lhs = sub(lhs, rhs);
  return lhs;
}
vec3 &operator*=(vec3 &lhs, float rhs) {
  lhs = mul(lhs, rhs);
  return lhs;
}
vec3 &operator/=(vec3 &lhs, float rhs) {
  lhs = div(lhs, rhs);
  return lhs;
}

vec4 operator-(const vec4 &v) { return mul(v, -1.f); }
vec4 operator+(const vec4 &lhs, const vec4 &rhs) { return add(lhs, rhs); }
vec4 operator-(const vec4 &lhs, const vec4 &rhs) { return sub(lhs, rhs); }
vec4 operator*(float lhs, const vec4 &rhs) { return mul(lhs, rhs); }
vec4 operator*(const vec4 &lhs, float rhs) { return mul(lhs, rhs); }
vec4 operator/(const vec4 &lhs, float rhs) { return div(lhs, rhs); }
vec4 &operator+=(vec4 &lhs, const vec4 &rhs) {
  lhs = add(lhs, rhs);
  return lhs;
}
vec4 &operator-=(vec4 &lhs, const vec4 &rhs) {
  lhs = sub(lhs, rhs);
  return lhs;
}
vec4 &operator*=(vec4 &lhs, float rhs) {
  lhs = mul(lhs, rhs);
  return lhs;
}
vec4 &operator/=(vec4 &lhs, float rhs) {
  lhs = div(lhs, rhs);
  return lhs;
}

float det(const mat3 &m) { return dot(m[0], cross(m[1], m[2])); }

mat3 transpose(const mat3 &m) {
  mat3 result;
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j)
      result[i][j] = m[j][i];
  return result;
}

mat3 inverse(const mat3 &m) {
  float d = det(m);
  vec3 r0 = cross(m[1], m[2]) / d;
  vec3 r1 = cross(m[2], m[0]) / d;
  vec3 r2 = cross(m[0], m[1]) / d;
  return mat(vec3(r0[0], r1[0], r2[0]), vec3(r0[1], r1[1], r2[1]),
             vec3(r0[2], r1[2], r2[2]));
}

mat3 mul(const mat3 &lhs, const mat3 &rhs) {
  mat3 result;
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      result[i][j] =
          lhs[i][0] * rhs[0][j] + lhs[i][1] * rhs[1][j] + lhs[i][2] * rhs[2][j];
    }
  }
  return result;
}

vec2 mul(const mat3 &lhs, const vec2 &rhs) {
  vec3 v(rhs[0], rhs[1], 1.0f);
  vec3 res = mul(lhs, v);
  if (res[2] != 0.0f)
    return vec2(res[0] / res[2], res[1] / res[2]);
  return vec2(res[0], res[1]);
}

vec3 mul(const mat3 &lhs, const vec3 &rhs) {
  return vec3(dot(lhs[0], rhs), dot(lhs[1], rhs), dot(lhs[2], rhs));
}

mat3 scaling(const vec2 &scale) {
  mat3 m = {};
  m[0][0] = scale[0];
  m[1][1] = scale[1];
  m[2][2] = 1.0f;
  return m;
}

mat3 translation(const vec2 &position) {
  mat3 m = {};
  m[0][0] = 1.0f;
  m[1][1] = 1.0f;
  m[2][2] = 1.0f;
  m[0][2] = position[0];
  m[1][2] = position[1];
  return m;
}

mat3 rotation(float radians) {
  float c = std::cos(radians);
  float s = std::sin(radians);
  mat3 m = {};
  m[0][0] = c;
  m[0][1] = -s;
  m[1][0] = s;
  m[1][1] = c;
  m[2][2] = 1.0f;
  return m;
}

mat3 operator*(const mat3 &lhs, const mat3 &rhs) { return mul(lhs, rhs); }
vec2 operator*(const mat3 &lhs, const vec2 &rhs) { return mul(lhs, rhs); }
vec3 operator*(const mat3 &lhs, const vec3 &rhs) { return mul(lhs, rhs); }
mat3 &operator*=(mat3 &lhs, const mat3 &rhs) {
  lhs = mul(lhs, rhs);
  return lhs;
}

static float det3(const mat4 &m, int r, int c) {
  mat3 sub;
  int si = 0;
  for (int i = 0; i < 4; ++i) {
    if (i == r)
      continue;
    int sj = 0;
    for (int j = 0; j < 4; ++j) {
      if (j == c)
        continue;
      sub[si][sj] = m[i][j];
      ++sj;
    }
    ++si;
  }
  return det(sub);
}

float det(const mat4 &m) {
  float d = 0.0f;
  float sign = 1.0f;
  for (int j = 0; j < 4; ++j) {
    d += sign * m[0][j] * det3(m, 0, j);
    sign = -sign;
  }
  return d;
}

mat4 transpose(const mat4 &m) {
  mat4 result;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j)
      result[i][j] = m[j][i];
  return result;
}

mat4 inverse(const mat4 &m) {
  float d = det(m);
  mat4 result;
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      float sign = ((i + j) % 2 == 0) ? 1.0f : -1.0f;
      result[j][i] = sign * det3(m, i, j) / d;
    }
  }
  return result;
}

mat4 mul(const mat4 &lhs, const mat4 &rhs) {
  mat4 result;
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      float sum = 0.0f;
      for (int k = 0; k < 4; ++k) {
        sum += lhs[i][k] * rhs[k][j];
      }
      result[i][j] = sum;
    }
  }
  return result;
}

vec3 mul(const mat4 &lhs, const vec3 &rhs) {
  vec4 v(rhs[0], rhs[1], rhs[2], 1.0f);
  vec4 res = mul(lhs, v);
  if (res[3] != 0.0f)
    return vec3(res[0] / res[3], res[1] / res[3], res[2] / res[3]);
  return vec3(res[0], res[1], res[2]);
}

vec4 mul(const mat4 &lhs, const vec4 &rhs) {
  vec4 result;
  for (int i = 0; i < 4; ++i) {
    result[i] = lhs[i][0] * rhs[0] + lhs[i][1] * rhs[1] + lhs[i][2] * rhs[2] +
                lhs[i][3] * rhs[3];
  }
  return result;
}

mat4 scaling(float uniformScale) {
  mat4 m = {};
  m[0][0] = uniformScale;
  m[1][1] = uniformScale;
  m[2][2] = uniformScale;
  m[3][3] = 1.0f;
  return m;
}

mat4 scaling(const vec3 &scale) {
  mat4 m = {};
  m[0][0] = scale[0];
  m[1][1] = scale[1];
  m[2][2] = scale[2];
  m[3][3] = 1.0f;
  return m;
}

mat4 translation(const vec3 &position) {
  mat4 m = {};
  m[0][0] = 1.0f;
  m[1][1] = 1.0f;
  m[2][2] = 1.0f;
  m[3][3] = 1.0f;
  m[0][3] = position[0];
  m[1][3] = position[1];
  m[2][3] = position[2];
  return m;
}

mat4 rotationX(float radians) {
  float c = std::cos(radians);
  float s = std::sin(radians);
  mat4 m = {};
  m[0][0] = 1.0f;
  m[1][1] = c;
  m[1][2] = -s;
  m[2][1] = s;
  m[2][2] = c;
  m[3][3] = 1.0f;
  return m;
}

mat4 rotationY(float radians) {
  float c = std::cos(radians);
  float s = std::sin(radians);
  mat4 m = {};
  m[0][0] = c;
  m[0][2] = s;
  m[1][1] = 1.0f;
  m[2][0] = -s;
  m[2][2] = c;
  m[3][3] = 1.0f;
  return m;
}

mat4 rotationZ(float radians) {
  float c = std::cos(radians);
  float s = std::sin(radians);
  mat4 m = {};
  m[0][0] = c;
  m[0][1] = -s;
  m[1][0] = s;
  m[1][1] = c;
  m[2][2] = 1.0f;
  m[3][3] = 1.0f;
  return m;
}

mat4 operator*(const mat4 &lhs, const mat4 &rhs) { return mul(lhs, rhs); }
vec3 operator*(const mat4 &lhs, const vec3 &rhs) { return mul(lhs, rhs); }
vec4 operator*(const mat4 &lhs, const vec4 &rhs) { return mul(lhs, rhs); }
mat4 &operator*=(mat4 &lhs, const mat4 &rhs) {
  lhs = mul(lhs, rhs);
  return lhs;
}

float degrees(float radians) { return radians * RAD2DEG; }
float radians(float degrees) { return degrees * DEG2RAD; }

} // namespace math
