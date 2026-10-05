#pragma once

#include "math/math.h"

#include <array>
#include <cassert>
#include <cstdint>
#include <vector>

struct ValueKey {
  float t = 0.0f;         // position along normalized lifetime [0,1]
  float size = 0.0f;      // value at this key
  float in_dt = 0.0f;     // incoming handle offset (points toward prev key,
  float in_dsize = 0.0f;  //   so in_dt is <= 0 for a forward-facing handle)
  float out_dt = 0.0f;    // outgoing handle offset (points toward next key,
  float out_dsize = 0.0f; //   so out_dt is >= 0)
};

struct ValueCurve {
  std::vector<ValueKey> keys = {
      {0.00f, 1.00f, 0.00f, 0.00f, 0.50f, 0.00f},
      {1.00f, 0.00f, -0.50f, 0.00f, 0.00f, 0.00f},
  };
  float max_size = 1.0f;

  float Evaluate(float t) const;
};

struct Particle {
  math::vec2 position;
  math::vec2 velocity;
  float world_size;
  float lifetime;
};

typedef class ParticleSimulation ParticleSimulation;

class ParticleEmitter {
public:
  static constexpr uint32_t INVALID_ID = UINT32_MAX;
  static constexpr uint32_t MAX_PARTICLES = 64;

  uint32_t id = INVALID_ID;
  ParticleSimulation *sim = nullptr;

  uint32_t min_particles = MAX_PARTICLES / 2;
  uint32_t max_particles = MAX_PARTICLES;

  float min_lifetime = 0.3f;
  float max_lifetime = 1.3f;

  math::vec2 position = {-7.0f, -5.0f};
  float min_spawn_offset = 0.15f;
  float max_spawn_offset = 1.0f;

  math::vec2 direction = {0.0f, 1.0f};
  float angle_rad = math::radians(15);

  float min_speed = 15.0f;
  float max_speed = 25.0f;

  float min_world_size = 0.75f;
  float max_world_size = 1.25f;

  ValueCurve size_curve = {};
  ValueCurve opacity_curve = {};

  std::array<Particle, MAX_PARTICLES> particles = {};
  uint32_t num_particles = 0;

  void Reset();
  void Restart();
  void ResetParticle(Particle *p);
  void StepParticle(Particle *p, float step);
  bool Dead(Particle *p);
  void Play();
  void Stop();
  bool Playing();

  ParticleEmitter(ParticleSimulation *sim) : sim(sim) {}
  ParticleEmitter(ParticleSimulation *sim, const uint32_t &min_particles,
                  const uint32_t &max_particles, float min_lifetime,
                  float max_lifetime, const math::vec2 &position,
                  const math::vec2 &direction, float angle_rad, float min_speed,
                  float max_speed)
      : id(INVALID_ID), sim(sim), min_particles(min_particles),
        max_particles(max_particles), min_lifetime(min_lifetime),
        max_lifetime(max_lifetime), position(position), direction(direction),
        angle_rad(angle_rad), min_speed(min_speed), max_speed(max_speed) {}
};

class ParticleSimulation {
public:
  math::vec2 gravity = {0.0f, -33.0f};
  math::vec2 wind = {-33.0f, 0.0f};

  float wind_freguency = 5.0f;
  float wind_strength = 10.0f;

  static constexpr uint32_t MAX_EMITTERS = 32;
  std::array<ParticleEmitter *, MAX_EMITTERS> emitters = {};
  uint32_t num_emitters = 0;

  struct Frame {
    static constexpr uint32_t MAX_PARTICLES =
        MAX_EMITTERS * ParticleEmitter::MAX_PARTICLES;
    std::array<Particle *, MAX_PARTICLES> particles = {};
    uint32_t num_particles = 0;
  } frame;

  void Reset();
  void Step(float dt, float t);
};
