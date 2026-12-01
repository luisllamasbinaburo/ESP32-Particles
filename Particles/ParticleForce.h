/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#pragma once

#include <M5Unified.h>

#include "Particle.h"

// A force adds an acceleration to every particle, every step
class ParticleForce
{
public:
	explicit ParticleForce(float strength) : Strength(strength) {}
	virtual ~ParticleForce() = default;

	float Strength;
	bool IsActive = true;

	virtual void Apply(Particle& particle) = 0;
	virtual void Render(M5Canvas& canvas) {}
};

// Same acceleration everywhere. Used for gravity, with Direction taken from the IMU.
class ParticleForceConstant : public ParticleForce
{
public:
	ParticleForceConstant(float strength, float dirX = 0, float dirY = 1)
		: ParticleForce(strength), Direction(dirX, dirY) {}

	Vector2D Direction;

	void Apply(Particle& particle) override;
};

// Pulls particles towards a point with a strength that decays as 1/distance
class ParticleForceAttractor : public ParticleForce
{
public:
	ParticleForceAttractor(float x, float y, float strength)
		: ParticleForce(strength), Origin(x, y) {}

	Vector2D Origin;
	uint16_t Color = 0x4208;   // dark grey

	void Apply(Particle& particle) override;
	void Render(M5Canvas& canvas) override;
};
