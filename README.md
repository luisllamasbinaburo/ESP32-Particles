# ESP32-Particles

A tilt-controlled particle system for the M5StickC Plus: thousands of particles fall, bounce and swirl, driven by the accelerometer.

<p align="center">
  <img src="docs/images/demo.gif" alt="Particles falling as the M5StickC Plus is tilted, swirling around two attractors, then raining through a pegboard upside down" width="380">
</p>

<p align="center">
  <img alt="Platform: ESP32" src="https://img.shields.io/badge/platform-ESP32-E7352C">
  <img alt="Device: M5StickC Plus" src="https://img.shields.io/badge/device-M5StickC%20Plus-FF6A13">
  <img alt="Framework: Arduino" src="https://img.shields.io/badge/framework-Arduino-00979D">
  <img alt="License: AGPL-3.0" src="https://img.shields.io/badge/license-AGPL--3.0-blue">
</p>

Emitters spray particles that fall wherever you tilt the device. They bounce off the screen borders and off obstacles, losing a bit of energy on every hit, and are pulled by attractors. Each particle is coloured by its speed, so the stream glows where it slows down and fades where it moves fast. It is a small 2D physics engine with no memory allocation per frame, handling up to 1,900 particles at once.

## Features

- Gravity follows the device, read from the IMU every frame.
- Point emitters with a fixed-size ring buffer: when it is full, new particles replace the oldest.
- Attractors that pull particles with a 1/distance force.
- Line and circle obstacles, with bounces that keep tangential speed and damp the normal one.
- Colour by speed, using 64-entry RGB565 palettes.
- Five scenes, laid out relative to the screen size.
- A PC simulator that runs the same code and generates the images of this README.

<p align="center">
  <img src="docs/images/scenes.png" alt="The five scenes: attractors, zigzag shelves, pegboard, an upside down cup and a circle" width="100%">
</p>

## How it works

Every frame the sketch reads the accelerometer, runs two physics steps and draws the result into an off-screen canvas, which is then pushed to the display in one go.

Each step, for every particle:

1. **Forces** add up an acceleration. Gravity is a constant force whose direction is the accelerometer reading, so particles always fall "down" in the real world. An attractor at `O` adds `(O - P) · k / |O - P|²`, a pull that fades as `k / distance`.
2. **Euler integration** moves it: `speed += acc`, `position += speed`. Units are pixels and steps, so there is no `dt` to carry around.
3. **Obstacles** check whether the particle *crossed* them between its previous and its new position, instead of whether it overlaps them. A fast particle that jumps 5 px in a step cannot tunnel through a 1 px line.
4. **Bounces** split the speed into a normal part `vn = (v · n) n` and a tangential part `vt = v - vn`, then `v = vt (1 - friction) - vn (1 - elastic)`. With an elastic loss of 0.8, a particle keeps 20% of its speed into the wall, so particles settle and pile up instead of bouncing forever.

The colour is a palette lookup by speed. Slow particles take the bright end of the palette, fast ones the dark end, which makes the emitters and the piles glow.

The scenes are designed on the 80x160 screen of the original M5StickC and scaled to the actual display. Gravity scales with the screen height, so particles take the same time to cross any screen.

## Hardware

| Device | Status | Notes |
|---|---|---|
| M5StickC Plus | 🟡 compiles, not tested on hardware | Main target, 135x240. Images come from the simulator |
| M5StickC Plus2 | 🟡 compiles, not tested on hardware | Same screen and IMU as the Plus |
| M5StickC | 🟡 compiles, not tested on hardware | 80x160, the original target of this project |
| M5Stack Core2 | 🟡 compiles, not tested on hardware | Tilt axes and touch buttons may not match the portrait screen |
| Boards without IMU (Cardputer...) | ❌ | Gravity would always point down |

It uses [M5Unified](https://github.com/m5stack/M5Unified), so the board is detected at run time and the same build runs on any of them.

## Controls

| Input | Action |
|---|---|
| Tilt | Gravity points where the device is tilted |
| Button A (front) | Emitters on / off. In the first scene they also jump to a random place |
| Button A, hold | Attractors on / off (first scene) |
| Button B (side) | Next scene |

Most scenes emit from the bottom. Turn the device upside down to make the particles fall through the obstacles.

## Getting started (Arduino IDE)

1. **ESP32 core.** In *File → Preferences → Additional boards manager URLs* add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`,
   then install **esp32** by Espressif Systems from *Tools → Board → Boards Manager*. Built with version 4.0.0.
2. **Libraries.** From *Sketch → Include Library → Manage Libraries*, install:
   - **M5Unified** by M5Stack, 0.3.1 or later
   - **M5GFX** by M5Stack, 0.3.1 or later (normally installed with M5Unified)
3. **Board.** *Tools → Board → esp32 → M5StickCPlus* (or `M5StickCPlus2`, `M5StickC`, `M5Core2`).
4. Open `Particles/Particles.ino`, select the port and upload.

With `arduino-cli`:

```bash
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus Particles
arduino-cli upload  -b esp32:esp32:m5stack_stickc_plus -p <PORT> Particles
```

## Configuration

At the top of `Particles/Particles.ino`:

| Constant | Default | Meaning |
|---|---|---|
| `FRAME_MS` | `33` | Frame time, ~30 fps |
| `PHYSICS_STEPS` | `2` | Physics steps per frame. More = faster motion, more CPU |
| `ROTATION` | `0` | Display rotation. Portrait matches the IMU mapping |

Each scene is a few lines in `Particles/Scenes.cpp`: emitter position, capacity and rate, gravity, obstacles and palette. Emitters (`ParticleSource`) also expose initial speed, particle size and the bounce losses.

## Simulator

`tools/simulator` compiles the real sketch for the PC against a minimal fake of M5Unified. A script there tilts the virtual device and presses its buttons, and the output is recorded to GIF and PNG. To regenerate `docs/images` (needs CMake, a C++17 compiler and ImageMagick):

```bash
bash tools/simulator/make_images.sh
```

See [tools/simulator/README.md](tools/simulator/README.md) for details.

## Project structure

```
Particles/
├── Particles.ino          setup() and loop(): IMU, buttons, frame timing
├── ParticleField.*        owns a scene, runs the physics step, renders
├── ParticleSource.*       point emitter with a ring buffer of particles
├── ParticleForce.*        constant force (gravity) and attractor
├── ParticleCollider.*     horizontal, vertical and circle obstacles
├── Particle.h, Vector2D.h particle state, Euler step and bounce
├── Scenes.*               the five demo scenes
└── Palettes.h             RGB565 palettes
tools/simulator/           PC simulator that generates the README images
```

## License

[GNU Affero General Public License v3.0](LICENSE).

Made by [Luis Llamas](https://www.luisllamas.es).
