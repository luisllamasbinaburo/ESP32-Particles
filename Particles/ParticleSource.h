/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#pragma once

#include <stdint.h>
#include <vector>

#include "Particle.h"

// Point emitter. Particles live in a fixed size ring buffer: when it is full,
// every new particle replaces the oldest one, so memory use never grows.
class ParticleSource
{
public:
	ParticleSource(float x, float y, uint16_t capacity, float rate);

	Vector2D Origin;
	bool IsActive = true;

	float EmissionRate;           // particles per step (fractional part is emitted randomly)
	float MinSpeed = 0.1f;        // initial speed range, px/step, random direction
	float MaxSpeed = 0.5f;
	float Size = 0;
	float LifeSpeedMin = 0.02f;
	float LifeSpeedMax = 0.3f;
	float ElasticLoss = 0.8f;
	float FrictionLoss = 0.1f;

	void Emit();                  // called once per step by the field
	void Clear() { _count = 0; _first = 0; }

	uint16_t Count() const { return _count; }
	Particle& Get(uint16_t i) { return _particles[(_first + i) % _particles.size()]; }

private:
	std::vector<Particle> _particles;
	uint16_t _first = 0;
	uint16_t _count = 0;

	void CreateParticle();
};
