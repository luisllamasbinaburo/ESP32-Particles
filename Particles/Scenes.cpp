/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#include <Arduino.h>

#include "Scenes.h"
#include "Palettes.h"

namespace Scenes
{
	// Reference screen the layouts are designed for
	static constexpr float REF_WIDTH = 80;
	static constexpr float REF_HEIGHT = 160;

	static constexpr int SOURCE_MARGIN = 5;     // px from the border for relocated emitters

	static const char* const NAMES[COUNT] = { "Attractors", "Zigzag", "Pegboard", "Cup", "Circle" };

	// Attractors of the current scene, so a long press can toggle them
	static std::vector<ParticleForceAttractor*> attractors;

	const char* Name(int index) { return NAMES[index]; }

	// Scales a point of the 80x160 reference layout to the real screen
	struct Layout
	{
		float sx, sy;
		float X(float x) const { return x * sx; }
		float Y(float y) const { return y * sy; }
	};

	// Two emitters, two attractors (off until a long press on A)
	static void BuildAttractors(ParticleField& field, const Layout& l)
	{
		field.Palette = PlasmaPalette;
		field.AddSource(l.X(15), l.Y(20), 950, 5.0f);
		field.AddSource(l.X(15), l.Y(80), 950, 5.0f);
		// The pull of an attractor is Strength / distance: scaling it by sy^2 keeps
		// the balance with gravity (scaled by sy) at distances scaled by sy
		const float strength = 0.6f * l.sy * l.sy;
		attractors.push_back(field.AddForce<ParticleForceAttractor>(l.X(40), l.Y(50), strength));
		attractors.push_back(field.AddForce<ParticleForceAttractor>(l.X(40), l.Y(110), strength));
		for (auto* attractor : attractors) attractor->IsActive = false;
	}

	// Shelves alternating left and right: turn the device upside down
	static void BuildZigzag(ParticleField& field, const Layout& l)
	{
		field.Palette = PlasmaPalette;
		field.AddSource(l.X(40), l.Y(150), 1000, 1.0f)->Size = 1;
		for (int i = 0; i < 5; i++)
		{
			const float x0 = (i % 2 == 0) ? 0 : REF_WIDTH / 2;
			field.AddCollider<ParticleColliderHorizontal>(l.X(x0), l.X(x0 + REF_WIDTH / 2), l.Y(20 + 20 * i));
		}
	}

	// Rows of short pegs, like a Galton board
	static void BuildPegboard(ParticleField& field, const Layout& l)
	{
		field.Palette = SpringPalette;
		field.AddSource(l.X(40), l.Y(150), 1000, 5.0f);

		// Row r (from the bottom) has r + 1 pegs, evenly spaced
		for (int row = 0; row < 5; row++)
		{
			const int pegs = row + 1;
			const float y = 100 - 20 * row;
			for (int k = 1; k <= pegs; k++)
			{
				const float x = REF_WIDTH * k / (pegs + 1);
				field.AddCollider<ParticleColliderHorizontal>(l.X(x - 2), l.X(x + 2), l.Y(y));
			}
		}
	}

	// An upside down cup: flip the device to fill it
	static void BuildCup(ParticleField& field, const Layout& l)
	{
		field.Palette = SpringPalette;
		field.AddSource(l.X(40), l.Y(150), 1000, 5.0f);
		field.AddCollider<ParticleColliderHorizontal>(l.X(20), l.X(60), l.Y(40));
		field.AddCollider<ParticleColliderVertical>(l.Y(40), l.Y(70), l.X(20));
		field.AddCollider<ParticleColliderVertical>(l.Y(40), l.Y(70), l.X(60));
	}

	// A round obstacle in the middle
	static void BuildCircle(ParticleField& field, const Layout& l)
	{
		field.Palette = SpringPalette;
		field.AddSource(l.X(40), l.Y(150), 1000, 5.0f);
		const float radius = 10 * (l.sx < l.sy ? l.sx : l.sy);
		field.AddCollider<ParticleColliderCircle>(l.X(40), l.Y(80), radius);
	}

	ParticleForceConstant* Load(int index, ParticleField& field)
	{
		field.Clear();
		attractors.clear();
		const Layout layout{ field.Width / REF_WIDTH, field.Height / REF_HEIGHT };

		// Gravity in px/step^2 for 1 g of acceleration, on the reference screen
		float gravity = 1.0f / 30.0f;

		switch (index)
		{
		case 0: BuildAttractors(field, layout); gravity = 1.0f / 50.0f; break;
		case 1: BuildZigzag(field, layout); gravity = 1.0f / 50.0f; break;
		case 2: BuildPegboard(field, layout); break;
		case 3: BuildCup(field, layout); break;
		default: BuildCircle(field, layout); break;
		}

		// Bigger screens get proportionally stronger gravity, so particles take
		// the same time to cross them
		return field.AddForce<ParticleForceConstant>(gravity * layout.sy);
	}

	void ToggleSources(int index, ParticleField& field)
	{
		for (auto& source : field.Sources)
		{
			source->IsActive = !source->IsActive;
			if (index == 0 && source->IsActive)
			{
				source->Origin.X = static_cast<float>(random(SOURCE_MARGIN, field.Width - SOURCE_MARGIN));
				source->Origin.Y = static_cast<float>(random(SOURCE_MARGIN, field.Height - SOURCE_MARGIN));
			}
		}
	}

	void ToggleAttractors()
	{
		for (auto* attractor : attractors) attractor->IsActive = !attractor->IsActive;
	}
}
