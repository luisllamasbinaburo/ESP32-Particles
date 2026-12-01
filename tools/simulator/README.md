# ESP32-Particles simulator

Compiles the real sketch for your PC, drives it with a script and records what it
draws. This is how the images of the main README are generated. It is also a quick
way to try new scenes without flashing a board.

## Build and run

You need CMake, a C++17 compiler (Visual Studio, GCC or Clang) and, for the scene
montage, ImageMagick 7. From the repository root:

```bash
bash tools/simulator/make_images.sh
```

This builds the simulator, runs it and writes:

- `docs/images/demo.gif`: the device tilted left and right, the attractors, then the pegboard upside down
- `docs/images/scenes.png`: one screenshot per scene

To build and run it by hand:

```bash
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
tools/simulator/build/Release/particles_sim <output_folder>   # Visual Studio
tools/simulator/build/particles_sim <output_folder>           # GCC / Clang
```

## How it works

- `fake/Arduino.h` and `fake/M5Unified.h` provide just the API the sketch uses: a 135x240 display,
  an off-screen canvas, the IMU and buttons A and B. Time is simulated and `random()` has a fixed
  seed, so every run produces the same images.
- `main.cpp` includes `Particles.ino` as is and calls `setup()` and `loop()`. A script sets the
  tilt angle (converted to accelerometer readings) and queues button clicks.
- Each frame is drawn inside a sketch of the device, rotated by the tilt angle.
- `GifWriter.h` is a minimal animated GIF encoder. Pixels that did not change are stored as
  transparent, which keeps the GIF small.
