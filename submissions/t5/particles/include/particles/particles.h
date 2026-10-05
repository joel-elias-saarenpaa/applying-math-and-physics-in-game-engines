#pragma once

#include "math/math.h"

#include <cassert>
#include <cstdint>
#include <array>

struct Particle {
	math::vec2 position;
	math::vec2 direction;
	math::vec2 velocity;
};

typedef class ParticleSimulation;

class ParticleEmitter {
public:
	static constexpr uint32_t INVALID_ID = UINT32_MAX;

	uint32_t id = INVALID_ID;
	ParticleSimulation* sim = nullptr;

	uint32_t min_particles = 10;
	uint32_t max_particles = 30;
	float min_lifetime = 10.0f;
	float max_lifetime = 10.0f;

	math::vec2 position = { 0.0f, 0.0f };
	math::vec2 direction = { 0.0f, 1.0f };
	float angle_rad = 0.0f;
	float min_speed = 1.0f;
	float max_speed = 2.0f;

	void Play();
	void Stop();
	bool Playing();


	ParticleEmitter(ParticleSimulation* sim) : sim(sim) {}
	ParticleEmitter(ParticleSimulation* sim, const uint32_t& min_particles, const uint32_t& max_particles, float min_lifetime, float max_lifetime, const math::vec2& position, const math::vec2& direction, float angle_rad, float min_speed, float max_speed)
		: id(INVALID_ID), sim(sim), min_particles(min_particles), max_particles(max_particles), min_lifetime(min_lifetime), max_lifetime(max_lifetime), position(position), direction(direction), angle_rad(angle_rad), min_speed(min_speed), max_speed(max_speed)
	{}
};

class ParticleSimulation {
public:
	math::vec2 gravity = { 0.0f, -9.81f };
	math::vec2 wind = { 1.0f,1.0f };

	static constexpr uint32_t MAX_EMITTERS = 32;
	std::array<ParticleEmitter*, MAX_EMITTERS> emitters = {};
	uint32_t num_emitters = 0;

	struct Frame {
		static constexpr uint32_t MAX_PARTICLES = 128;
		std::array<Particle, MAX_PARTICLES> particles = {};
		uint32_t num_particles = 0;
	} frame;

	void Step(float dt);
};

