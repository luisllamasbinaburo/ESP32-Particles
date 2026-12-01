/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses>
****************************************************/

// Particle system for the M5StickC Plus: emitters, gravity from the IMU,
// attractors and obstacles, with particles coloured by their speed.
//
//   Button A          emitters on / off
//   Button A (hold)   attractors on / off (first scene)
//   Button B          next scene
//   Tilt              gravity follows the device

#include <M5Unified.h>

#include "ParticleField.h"
#include "Scenes.h"

static constexpr uint8_t ROTATION = 0;        // portrait, as the IMU axes are mapped below
static constexpr uint32_t FRAME_MS = 33;      // ~30 fps, so the physics runs at the same pace on every board
static constexpr int PHYSICS_STEPS = 2;       // physics steps per frame: more = faster motion

M5Canvas canvas(&M5.Display);
ParticleField field;
ParticleForceConstant* gravity = nullptr;
int scene = 0;

void loadScene(int index)
{
	scene = index;
	gravity = Scenes::Load(scene, field);
}

void setup()
{
	auto cfg = M5.config();
	M5.begin(cfg);
	M5.Display.setRotation(ROTATION);

	canvas.setColorDepth(16);
	canvas.createSprite(M5.Display.width(), M5.Display.height());

	field.Begin(canvas.width(), canvas.height());
	loadScene(0);
}

void loop()
{
	const uint32_t frameStart = millis();
	M5.update();

	if (M5.BtnA.wasClicked()) Scenes::ToggleSources(scene, field);
	if (M5.BtnA.wasHold()) Scenes::ToggleAttractors();
	if (M5.BtnB.wasClicked()) loadScene((scene + 1) % Scenes::COUNT);

	// Gravity points where the device is tilted. The accelerometer reads +1 g on
	// the axis pointing up, so particles fall along -X and +Y of the screen.
	float accX = 0, accY = 0, accZ = 0;
	if (M5.Imu.getAccel(&accX, &accY, &accZ))
	{
		gravity->Direction.X = -accX;
		gravity->Direction.Y = accY;
	}

	for (int i = 0; i < PHYSICS_STEPS; i++) field.Update();
	field.Render(canvas);
	canvas.pushSprite(0, 0);

	const uint32_t elapsed = millis() - frameStart;
	if (elapsed < FRAME_MS) delay(FRAME_MS - elapsed);
}
