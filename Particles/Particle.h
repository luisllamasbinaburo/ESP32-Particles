/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#pragma once

#include "Vector2D.h"

// A point mass integrated with explicit Euler.
// Units are pixels and steps: Speed is px/step, Acc is px/step^2.
struct Particle
{
	Vector2D Position;
	Vector2D LastPosition;   // position before the last step, used to detect crossings
	Vector2D Speed;
	Vector2D Acc;            // accumulated by the forces, cleared after each step

	float Size = 0;          // radius in pixels (0 = single pixel)
	float LifeTime = 0;
	float LifeSpeed = 0;

	// Fraction of the normal / tangential speed lost when bouncing against a wall
	float ElasticLoss = 0.8f;
	float FrictionLoss = 0.1f;

	void Update()
	{
		LastPosition = Position;
		Speed += Acc;
		Position += Speed;
		Acc = Vector2D();
		LifeTime += LifeSpeed;
	}

	float GetSpeed() const { return Speed.Length(); }

	// Bounce on a surface with the given unit normal: the normal component of the
	// speed is reversed and damped, the tangential one is only damped by friction.
	void Bounce(const Vector2D& normal, float elasticLoss, float frictionLoss)
	{
		const Vector2D normalSpeed = normal * Speed.Dot(normal);
		const Vector2D tangentSpeed = Speed - normalSpeed;
		Speed = tangentSpeed * (1.0f - frictionLoss) - normalSpeed * (1.0f - elasticLoss);
	}
};
