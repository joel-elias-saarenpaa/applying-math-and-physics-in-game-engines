#include "particles/particles.h"

#include <algorithm>
#include <cmath>

// Cubic Bezier on one axis
static float bezier_axis(float p0, float p1, float p2, float p3, float u) {
  float v = 1.0f - u;
  return v * v * v * p0 + 3.0f * v * v * u * p1 + 3.0f * v * u * u * p2 +
         u * u * u * p3;
}

static float bezier_axis_deriv(float p0, float p1, float p2, float p3,
                               float u) {
  float v = 1.0f - u;
  return 3.0f * v * v * (p1 - p0) + 6.0f * v * u * (p2 - p1) +
         3.0f * u * u * (p3 - p2);
}

// Solve for u in [0,1] such that bezier_axis(p0,p1,p2,p3,u) == target
// Newton-Raphson
// Assumes the segment's x is monotonic (control points
// stay between the endpoints in x)
static float bezier_solve_u(float p0, float p1, float p2, float p3,
                            float target) {
  float denom = p3 - p0;
  float u = (std::fabs(denom) > 1e-9f)
                ? std::clamp((target - p0) / denom, 0.0f, 1.0f)
                : 0.0f;
  for (int it = 0; it < 8; ++it) {
    float x = bezier_axis(p0, p1, p2, p3, u) - target;
    float dx = bezier_axis_deriv(p0, p1, p2, p3, u);
    if (std::fabs(dx) < 1e-7f)
      break;
    float du = x / dx;
    u = std::clamp(u - du, 0.0f, 1.0f);
    if (std::fabs(du) < 1e-7f)
      break;
  }
  return u;
}

float ValueCurve::Evaluate(float t) const {
  if (keys.empty())
    return 0.0f;
  if (t <= keys.front().t)
    return keys.front().size;
  if (t >= keys.back().t)
    return keys.back().size;

  for (size_t i = 1; i < keys.size(); ++i) {
    if (t <= keys[i].t) {
      const ValueKey &a = keys[i - 1];
      const ValueKey &b = keys[i];
      float p0x = a.t, p0y = a.size;
      float p1x = a.t + a.out_dt, p1y = a.size + a.out_dsize;
      float p2x = b.t + b.in_dt, p2y = b.size + b.in_dsize;
      float p3x = b.t, p3y = b.size;
      float u = bezier_solve_u(p0x, p1x, p2x, p3x, t);
      return bezier_axis(p0y, p1y, p2y, p3y, u);
    }
  }
  return keys.back().size;
}

// cheap 1D value noise
static float hash(int x) {
  x = (x << 13) ^ x;
  return 1.0f - ((x * (x * x * 15731 + 789221) + 1376312589) & 0x7fffffff) /
                    1073741824.0f;
}

static float smooth_noise(float x) {
  int i = (int)std::floor(x);
  float f = x - i;
  float u = f * f * (3.0f - 2.0f * f); // smoothstep
  return hash(i) * (1.0f - u) + hash(i + 1) * u;
}

void ParticleEmitter::Reset() {
  min_particles = MAX_PARTICLES / 2;
  max_particles = MAX_PARTICLES;
  min_lifetime = 0.3f;
  max_lifetime = 1.3f;
  position = {-7.0f, -5.0f};
  min_spawn_offset = 0.15f;
  max_spawn_offset = 1.0f;
  direction = {0.0f, 1.0f};
  angle_rad = math::radians(15);
  min_speed = 15.0f;
  max_speed = 25.0f;
  min_world_size = 0.75f;
  max_world_size = 1.25f;
  size_curve = ValueCurve{};
  opacity_curve = ValueCurve{};

  Restart();
}

void ParticleEmitter::Restart() {
  num_particles = 0;

  assert(min_particles > 0);
  assert(max_particles <= MAX_PARTICLES);
  uint32_t target = (uint32_t)math::random_range(min_particles, max_particles);

  for (uint32_t i = 0; i < target; i++) {
    Particle *p = &particles[i];
    ResetParticle(p);

    const float age_t = math::random_range(0.0f, p->lifetime);
    StepParticle(p, age_t);
  }

  num_particles = target;
}

void ParticleEmitter::ResetParticle(Particle *p) {
  assert(p);
  if (!p) {
    return;
  }

  const float base_angle = std::atan2(direction[1], direction[0]);
  const float rand_angle = math::random_range(-angle_rad, angle_rad);
  const float angle = base_angle + rand_angle;

  const math::vec2 dir = {
      std::cos(angle),
      std::sin(angle),
  };

  const float offset_radius =
      math::random_range(min_spawn_offset, max_spawn_offset);

  const math::vec2 spawn_offset = dir * offset_radius;

  const float speed = math::random_range(min_speed, max_speed);
  const float world_size = math::random_range(min_world_size, max_world_size);
  const float lifetime = math::random_range(min_lifetime, max_lifetime);

  p->velocity = dir * speed;
  p->position = position + spawn_offset;
  p->world_size = world_size;
  p->lifetime = lifetime;
}

void ParticleEmitter::StepParticle(Particle *p, float d) {
  p->lifetime -= d;

  const math::vec2 a = sim->gravity + sim->wind;

  p->velocity += a * d;
  p->position += p->velocity * d;
}

bool ParticleEmitter::Dead(Particle *p) { return p->lifetime <= FLT_EPSILON; }

void ParticleEmitter::Play() {
  assert(sim->num_emitters + 1 <= ParticleSimulation::MAX_EMITTERS);

  if (sim->num_emitters + 1 > ParticleSimulation::MAX_EMITTERS) {
    return;
  }

  // Add emitter
  id = sim->num_emitters++;
  sim->emitters[id] = this;

  // Add particles
  Restart();
}

void ParticleEmitter::Stop() {
  num_particles = 0;

  sim->emitters[id] =
      sim->emitters[sim->num_emitters - 1]; // swap last to remove idx
  sim->num_emitters--;                      // remove last slot

  id = INVALID_ID;
}

bool ParticleEmitter::Playing() { return id != INVALID_ID; }

void ParticleSimulation::Reset() {
  gravity = {0.0f, -33.0f};
  wind = {0.0f, 0.0f};
  wind_freguency = 5.0f;
  wind_strength = 10.0f;
}

void ParticleSimulation::Step(float dt, float t) {
  float angle = smooth_noise(t) * math::PI; // range roughly [-π, π]
  wind[0] = std::cos(angle) * wind_strength;
  wind[1] = 0.0f;

  // Update particles
  frame.num_particles = 0;
  for (uint32_t i = 0; i < num_emitters; i++) {
    ParticleEmitter *emitter = emitters[i];
    for (uint32_t j = 0; j < emitter->num_particles; j++) {
      Particle *p = &emitter->particles[j];

      if (emitter->Dead(p)) {
        emitter->ResetParticle(p);
      }

      emitter->StepParticle(p, dt);

      frame.particles[frame.num_particles++] = p;
    }
  }
}
