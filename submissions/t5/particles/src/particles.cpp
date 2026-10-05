#include "particles/particles.h"

void ParticleEmitter::Play()
{
	assert(sim->num_emitters + 1 <= ParticleSimulation::MAX_EMITTERS);

	if (sim->num_emitters + 1 > ParticleSimulation::MAX_EMITTERS) {
		return;
	}

	id = sim->num_emitters++;
	sim->emitters[id] = this;
}

void ParticleEmitter::Stop()
{
	sim->emitters[id] = sim->emitters[sim->num_emitters]; // swap last to remove idx
	sim->num_emitters--; // remove last slot

	id = INVALID_ID;
}

bool ParticleEmitter::Playing()
{
	return id != INVALID_ID;
}

void ParticleSimulation::Step(float dt)
{

}


