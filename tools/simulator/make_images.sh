#!/usr/bin/env bash
# Regenerates docs/images from the simulator. Run from the repository root.
# Needs CMake, a C++17 compiler and ImageMagick 7 (magick).
set -euo pipefail

cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release

SIM=tools/simulator/build/Release/particles_sim     # Visual Studio
[ -x "$SIM" ] || [ -x "$SIM.exe" ] || SIM=tools/simulator/build/particles_sim

OUT=docs/images
TMP=$(mktemp -d)
"$SIM" "$TMP"
mv "$TMP/demo.gif" "$OUT/demo.gif"

# Scene screenshots. Scenes 2-5 are captured upside down: rotate them so they
# look as they do when holding the device that way.
names=(Attractors Zigzag Pegboard Cup Circle)
for i in 1 2 3 4 5; do
  rotate=180; [ "$i" = 1 ] && rotate=0
  magick "$TMP/scene$i.ppm" -rotate $rotate -set label "$i. ${names[$((i - 1))]}" "$TMP/scene$i.png"
done
magick montage "$TMP"/scene{1,2,3,4,5}.png -tile 5x -geometry +10+10 \
  -background "#0d1117" -fill "#c9d1d9" -pointsize 22 "$OUT/scenes.png"

rm -r "$TMP"
ls -l "$OUT"
