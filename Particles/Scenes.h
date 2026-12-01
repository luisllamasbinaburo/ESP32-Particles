/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#pragma once

#include "ParticleField.h"

// The demo scenes. Layouts are designed on the 80x160 screen of the original
// M5StickC and scaled to the actual screen size.
namespace Scenes
{
	constexpr int COUNT = 5;

	const char* Name(int index);

	// Clears the field and builds the scene. Returns the gravity force, whose
	// direction the sketch updates from the IMU every frame.
	ParticleForceConstant* Load(int index, ParticleField& field);

	// Button A: switches the emitters on and off. In the first scene they also
	// jump to a random place every time they are switched on.
	void ToggleSources(int index, ParticleField& field);

	// Long press on button A: switches the attractors (if any) on and off
	void ToggleAttractors();
}
