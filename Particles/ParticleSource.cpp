/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#include <Arduino.h>

#include "ParticleSource.h"
#include "RandomFloat.h"

ParticleSource::ParticleSource(float x, float y, uint16_t capacity, float rate)
	: Origin(x, y), EmissionRate(rate), _particles(capacity)
{
}

void ParticleSource::Emit()
{
	if (!IsActive) return;

	// A rate of 2.3 emits 2 particles, plus a third one 30% of the steps
	int count = static_cast<int>(EmissionRate);
	if (RandomFloat(0, 1) < EmissionRate - count) count++;

	for (int i = 0; i < count; i++) CreateParticle();
}

void ParticleSource::CreateParticle()
{
	const uint16_t capacity = static_cast<uint16_t>(_particles.size());
	uint16_t index;
	if (_count < capacity)
	{
		index = (_first + _count) % capacity;
		_count++;
	}
	else
	{
		index = _first;                   // overwrite the oldest particle
		_first = (_first + 1) % capacity;
	}

	const float speed = RandomFloat(MinSpeed, MaxSpeed);
	const float angle = RandomFloat(0, 2 * PI);

	Particle& p = _particles[index];
	p.Position = Origin;
	p.LastPosition = Origin;
	p.Speed = Vector2D(speed * cosf(angle), speed * sinf(angle));
	p.Acc = Vector2D();
	p.Size = Size;
	p.LifeTime = 0;
	p.LifeSpeed = RandomFloat(LifeSpeedMin, LifeSpeedMax);
	p.ElasticLoss = ElasticLoss;
	p.FrictionLoss = FrictionLoss;
}
