/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#pragma once

#include <M5Unified.h>

#include "Particle.h"

// An obstacle. Collisions are detected by checking whether the particle crossed
// the obstacle between its last and its current position, so fast particles
// cannot tunnel through thin lines.
class ParticleCollider
{
public:
	virtual ~ParticleCollider() = default;

	float ElasticLoss = 0.85f;
	float FrictionLoss = 0.1f;
	bool IsActive = true;
	uint16_t Color = TFT_WHITE;

	virtual void Apply(Particle& particle) = 0;
	virtual void Render(M5Canvas& canvas) = 0;
};

// Horizontal segment from (x0, y) to (x1, y)
class ParticleColliderHorizontal : public ParticleCollider
{
public:
	ParticleColliderHorizontal(float x0, float x1, float y) : X0(x0), X1(x1), Y(y) {}

	float X0, X1, Y;

	void Apply(Particle& particle) override;
	void Render(M5Canvas& canvas) override;
};

// Vertical segment from (x, y0) to (x, y1)
class ParticleColliderVertical : public ParticleCollider
{
public:
	ParticleColliderVertical(float y0, float y1, float x) : Y0(y0), Y1(y1), X(x) {}

	float Y0, Y1, X;

	void Apply(Particle& particle) override;
	void Render(M5Canvas& canvas) override;
};

// Circle. Particles bounce on it from outside and from inside.
class ParticleColliderCircle : public ParticleCollider
{
public:
	ParticleColliderCircle(float x, float y, float radius) : Center(x, y), Radius(radius) {}

	Vector2D Center;
	float Radius;

	void Apply(Particle& particle) override;
	void Render(M5Canvas& canvas) override;
};
