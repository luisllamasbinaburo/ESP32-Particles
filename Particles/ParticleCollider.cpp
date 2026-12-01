/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#include "ParticleCollider.h"

static bool InRange(float value, float min, float max) { return value >= min && value <= max; }

void ParticleColliderHorizontal::Apply(Particle& p)
{
	if (!InRange(p.Position.X, X0, X1) && !InRange(p.LastPosition.X, X0, X1)) return;

	if (p.LastPosition.Y <= Y && p.Position.Y > Y)          // crossed downwards
	{
		p.Position.Y = Y - 1 - p.Size;
		p.Bounce(Vector2D(0, -1), ElasticLoss, FrictionLoss);
	}
	else if (p.LastPosition.Y >= Y && p.Position.Y < Y)     // crossed upwards
	{
		p.Position.Y = Y + 1 + p.Size;
		p.Bounce(Vector2D(0, 1), ElasticLoss, FrictionLoss);
	}
}

void ParticleColliderHorizontal::Render(M5Canvas& canvas)
{
	canvas.drawFastHLine(static_cast<int>(X0), static_cast<int>(Y), static_cast<int>(X1 - X0) + 1, Color);
}

void ParticleColliderVertical::Apply(Particle& p)
{
	if (!InRange(p.Position.Y, Y0, Y1) && !InRange(p.LastPosition.Y, Y0, Y1)) return;

	if (p.LastPosition.X <= X && p.Position.X > X)          // crossed to the right
	{
		p.Position.X = X - 1 - p.Size;
		p.Bounce(Vector2D(-1, 0), ElasticLoss, FrictionLoss);
	}
	else if (p.LastPosition.X >= X && p.Position.X < X)     // crossed to the left
	{
		p.Position.X = X + 1 + p.Size;
		p.Bounce(Vector2D(1, 0), ElasticLoss, FrictionLoss);
	}
}

void ParticleColliderVertical::Render(M5Canvas& canvas)
{
	canvas.drawFastVLine(static_cast<int>(X), static_cast<int>(Y0), static_cast<int>(Y1 - Y0) + 1, Color);
}

void ParticleColliderCircle::Apply(Particle& p)
{
	const float radiusSq = Radius * Radius;
	const bool wasInside = (p.LastPosition - Center).LengthSquared() < radiusSq;
	const bool isInside = (p.Position - Center).LengthSquared() < radiusSq;
	if (wasInside == isInside) return;

	// Outward normal at the point where the particle was before crossing
	Vector2D normal = wasInside ? p.Position - Center : p.LastPosition - Center;
	const float length = normal.Length();
	if (length <= 0) return;
	normal *= 1.0f / length;

	// Put the particle back on the side it came from, just off the surface
	const float offset = wasInside ? Radius - 1 - p.Size : Radius + 1 + p.Size;
	p.Position = Center + normal * offset;
	p.Bounce(normal, ElasticLoss, FrictionLoss);
}

void ParticleColliderCircle::Render(M5Canvas& canvas)
{
	canvas.drawCircle(static_cast<int>(Center.X), static_cast<int>(Center.Y), static_cast<int>(Radius), Color);
}
