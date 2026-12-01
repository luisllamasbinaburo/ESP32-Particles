/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#include "ParticleForce.h"

// Below this squared distance (px^2) the attraction stops growing, so particles
// passing right over the attractor are not shot out at absurd speeds
static constexpr float ATTRACTOR_MIN_DISTANCE_SQ = 1.0f;

void ParticleForceConstant::Apply(Particle& particle)
{
	particle.Acc += Direction * Strength;
}

void ParticleForceAttractor::Apply(Particle& particle)
{
	const Vector2D toOrigin = Origin - particle.Position;
	float distanceSq = toOrigin.LengthSquared();
	if (distanceSq < ATTRACTOR_MIN_DISTANCE_SQ) distanceSq = ATTRACTOR_MIN_DISTANCE_SQ;

	// |toOrigin| * Strength / d^2 = Strength / d
	particle.Acc += toOrigin * (Strength / distanceSq);
}

void ParticleForceAttractor::Render(M5Canvas& canvas)
{
	if (IsActive) canvas.drawCircle(static_cast<int>(Origin.X), static_cast<int>(Origin.Y), 2, Color);
}
