/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#include "ParticleField.h"

void ParticleField::Clear()
{
	Sources.clear();
	Forces.clear();
	Colliders.clear();
}

void ParticleField::Update()
{
	for (auto& source : Sources)
	{
		source->Emit();

		for (uint16_t i = 0; i < source->Count(); i++)
		{
			Particle& particle = source->Get(i);

			// 1. Forces accumulate an acceleration
			for (auto& force : Forces)
				if (force->IsActive) force->Apply(particle);

			// 2. Euler step
			particle.Update();

			// 3. Obstacles and screen borders correct the new position
			for (auto& collider : Colliders)
				if (collider->IsActive) collider->Apply(particle);

			BounceOnWalls(particle);
		}
	}
}

void ParticleField::BounceOnWalls(Particle& p)
{
	const float maxX = Width - 1;
	const float maxY = Height - 1;

	if (p.Position.X < 0) { p.Position.X = 0; p.Bounce(Vector2D(1, 0), p.ElasticLoss, p.FrictionLoss); }
	else if (p.Position.X > maxX) { p.Position.X = maxX; p.Bounce(Vector2D(-1, 0), p.ElasticLoss, p.FrictionLoss); }

	if (p.Position.Y < 0) { p.Position.Y = 0; p.Bounce(Vector2D(0, 1), p.ElasticLoss, p.FrictionLoss); }
	else if (p.Position.Y > maxY) { p.Position.Y = maxY; p.Bounce(Vector2D(0, -1), p.ElasticLoss, p.FrictionLoss); }
}

uint16_t ParticleField::GetColor(const Particle& particle) const
{
	int index = static_cast<int>(particle.GetSpeed() * SpeedToColor);
	if (index > 63) index = 63;
	return Palette[63 - index];
}

void ParticleField::Render(M5Canvas& canvas)
{
	canvas.fillScreen(TFT_BLACK);

	for (auto& source : Sources)
	{
		for (uint16_t i = 0; i < source->Count(); i++)
		{
			const Particle& p = source->Get(i);
			const int x = static_cast<int>(p.Position.X);
			const int y = static_cast<int>(p.Position.Y);
			if (p.Size < 1) canvas.drawPixel(x, y, GetColor(p));
			else canvas.fillCircle(x, y, static_cast<int>(p.Size), GetColor(p));
		}
	}

	for (auto& force : Forces) force->Render(canvas);

	for (auto& collider : Colliders)
		if (collider->IsActive) collider->Render(canvas);
}
