#include "particles.h"

ParticleEmitter *ParticleSimulation::Create(const math::vec2& position, const math::vec2& direction, float angle_rad, float min_speed, float max_speed)
{
	uint32_t id = num_emitters++;
	ParticleEmitter* emitter = &emitters[id];
	*emitter = ParticleEmitter(id, position, direction, angle_rad, min_speed, max_speed);
	return emitter;
}

void ParticleSimulation::Destroy(ParticleEmitter* emitter)
{
	ParticleEmitter* last = &emitters[num_emitters];
}

void ParticleSimulation::Step(float dt)
{}

void ParticleEmitter::Play()
{

}

ParticleEmitter::ParticleEmitter(const uint32_t& id, const math::vec2& position, const math::vec2& direction, float angle_rad, float min_speed, float max_speed)
	: id(id), position(position), direction(direction), angle_rad(angle_rad), min_speed(min_speed), max_speed(max_speed)
{}
