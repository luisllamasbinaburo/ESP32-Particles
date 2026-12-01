/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#pragma once

#include <memory>
#include <vector>

#include <M5Unified.h>

#include "ParticleSource.h"
#include "ParticleForce.h"
#include "ParticleCollider.h"

// Owns the sources, forces and colliders of a scene, moves the particles
// one step at a time and draws them coloured by speed.
class ParticleField
{
public:
	int Width = 0;
	int Height = 0;

	const uint16_t* Palette = nullptr;   // 64 RGB565 colours, index 0 = fastest
	float SpeedToColor = 35.0f;          // palette entries per px/step of speed

	std::vector<std::unique_ptr<ParticleSource>> Sources;
	std::vector<std::unique_ptr<ParticleForce>> Forces;
	std::vector<std::unique_ptr<ParticleCollider>> Colliders;

	void Begin(int width, int height) { Width = width; Height = height; }
	void Clear();

	template <typename... Args> ParticleSource* AddSource(Args... args)
	{
		Sources.emplace_back(new ParticleSource(args...));
		return Sources.back().get();
	}

	template <typename T, typename... Args> T* AddForce(Args... args)
	{
		T* force = new T(args...);
		Forces.emplace_back(force);
		return force;
	}

	template <typename T, typename... Args> T* AddCollider(Args... args)
	{
		T* collider = new T(args...);
		Colliders.emplace_back(collider);
		return collider;
	}

	void Update();
	void Render(M5Canvas& canvas);

private:
	void BounceOnWalls(Particle& particle);
	uint16_t GetColor(const Particle& particle) const;
};
