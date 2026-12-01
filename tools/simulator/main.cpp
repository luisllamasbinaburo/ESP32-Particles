// ESP32-Particles simulator
// Compiles the real sketch for the PC, drives it with a script (tilt angle and
// button presses) and records what it draws. Generates the images of the README.
//
//   particles_sim [output_folder]

#include <cmath>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

#include "Arduino.h"
#include "M5Unified.h"
#include "GifWriter.h"

unsigned long g_simMillis = 0;

#include "../../Particles/Particles.ino"
#include "../../Particles/Palettes.h"

// ---------------------------------------------------------------------------
// Colours. A GIF has a single palette of up to 256 colours: index 0 is
// "unchanged since the previous frame" (transparent), then the background and
// the device body, then every colour the sketch can draw.

static const uint32_t BODY = 0xFF6A13, BODY_DARK = 0xC94E08, BUTTON = 0xE85A0C, BUTTON_PRESSED = 0xFFC08A;
static const uint32_t BEZEL = 0x111111, BACKGROUND = 0x0D1117;

static uint32_t Rgb565To888(uint16_t c)
{
	uint32_t r = (c >> 11) & 0x1F, g = (c >> 5) & 0x3F, b = c & 0x1F;
	return ((r * 255 / 31) << 16) | ((g * 255 / 63) << 8) | (b * 255 / 31);
}

class ColorTable
{
public:
	std::vector<uint32_t> Rgb{ 0x000000 };   // 0 = transparent
	std::unordered_map<uint32_t, uint8_t> Index;

	ColorTable()
	{
		for (uint32_t c : { BACKGROUND, BODY, BODY_DARK, BUTTON, BUTTON_PRESSED, BEZEL }) Add(c);
		for (uint16_t c : PlasmaPalette) Add565(c);
		for (uint16_t c : SpringPalette) Add565(c);
		for (uint16_t c : { (uint16_t)TFT_BLACK, (uint16_t)TFT_WHITE, (uint16_t)0x4208 }) Add565(c);
	}

	uint8_t Of(uint32_t rgb) const
	{
		auto it = Index.find(rgb);
		if (it == Index.end()) { printf("Colour %06X not in the GIF palette\n", rgb); return 0; }
		return it->second;
	}
	uint8_t Of565(uint16_t c) const { return Of(Rgb565To888(c)); }

private:
	void Add(uint32_t rgb) { if (!Index.count(rgb)) { Index[rgb] = (uint8_t)Rgb.size(); Rgb.push_back(rgb); } }
	void Add565(uint16_t c) { Add(Rgb565To888(c)); }
};

static ColorTable colors;

// ---------------------------------------------------------------------------
// Indexed image and the M5StickC Plus drawn around the screen

struct Image
{
	int W, H;
	std::vector<uint8_t> Px;
	Image(int w, int h) : W(w), H(h), Px(size_t(w) * h, colors.Of(BACKGROUND)) {}
	uint8_t& At(int x, int y) { return Px[size_t(y) * W + x]; }
	uint8_t Get(int x, int y) const { return (x >= 0 && y >= 0 && x < W && y < H) ? Px[size_t(y) * W + x] : colors.Of(BACKGROUND); }

	void FillRoundRect(int x0, int y0, int w, int h, int r, uint8_t c)
	{
		for (int y = y0; y < y0 + h; y++)
			for (int x = x0; x < x0 + w; x++)
			{
				const int dx = x < x0 + r ? x0 + r - x : (x >= x0 + w - r ? x - (x0 + w - r - 1) : 0);
				const int dy = y < y0 + r ? y0 + r - y : (y >= y0 + h - r ? y - (y0 + h - r - 1) : 0);
				if (dx * dx + dy * dy <= r * r && x >= 0 && y >= 0 && x < W && y < H) At(x, y) = c;
			}
	}
};

static const int SCALE = 2;                       // screen pixels are drawn as 2x2 blocks
static const int SCREEN_W = 135 * SCALE, SCREEN_H = 240 * SCALE;
static const int BEZEL_W = 10, SIDE = 22, TOP = 36, BOTTOM = 150, KEY_B = 8;
static const int BODY_W = SCREEN_W + 2 * (BEZEL_W + SIDE), BODY_H = TOP + SCREEN_H + 2 * BEZEL_W + BOTTOM;
static const int DEVICE_W = BODY_W + 2 * KEY_B, DEVICE_H = BODY_H;
static const int SCREEN_X = KEY_B + SIDE + BEZEL_W, SCREEN_Y = TOP + BEZEL_W;

static Image DrawDevice(bool pressA, bool pressB)
{
	Image img(DEVICE_W, DEVICE_H);

	// Button B on the right side, button A below the screen
	img.FillRoundRect(DEVICE_W - KEY_B - 4, 130, KEY_B + 4, 80, 4, colors.Of(pressB ? BUTTON_PRESSED : BODY_DARK));
	img.FillRoundRect(KEY_B, 0, BODY_W, BODY_H, 34, colors.Of(BODY));
	img.FillRoundRect(SCREEN_X - BEZEL_W, SCREEN_Y - BEZEL_W, SCREEN_W + 2 * BEZEL_W, SCREEN_H + 2 * BEZEL_W, 8, colors.Of(BEZEL));
	const int keyW = 120, keyH = 64;
	img.FillRoundRect(KEY_B + (BODY_W - keyW) / 2, SCREEN_Y + SCREEN_H + BEZEL_W + (BOTTOM - keyH) / 2, keyW, keyH, 18,
		colors.Of(pressA ? BUTTON_PRESSED : BUTTON));

	for (int y = 0; y < SCREEN_H; y++)
		for (int x = 0; x < SCREEN_W; x++)
			img.At(SCREEN_X + x, SCREEN_Y + y) = colors.Of565(M5.Display.px[size_t(y / SCALE) * M5.Display.w + x / SCALE]);
	return img;
}

// Rotates the device image (nearest neighbour) into a square frame, as if the
// user were holding it tilted by `degrees` clockwise
static void Rotate(const Image& src, Image& dst, float degrees)
{
	const float a = degrees * (float)PI / 180, c = cosf(a), s = sinf(a);
	const float cx = dst.W / 2.0f, cy = dst.H / 2.0f, sx = src.W / 2.0f, sy = src.H / 2.0f;
	for (int y = 0; y < dst.H; y++)
		for (int x = 0; x < dst.W; x++)
		{
			const float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
			dst.At(x, y) = src.Get((int)floorf(dx * c + dy * s + sx), (int)floorf(-dx * s + dy * c + sy));
		}
}

// ---------------------------------------------------------------------------
// Script: tilt keyframes and button events, in seconds

struct Key { float t, degrees; };
struct Event { float t; char button; bool hold; };

static float AngleAt(const std::vector<Key>& keys, float t)
{
	if (t <= keys.front().t) return keys.front().degrees;
	for (size_t i = 1; i < keys.size(); i++)
		if (t <= keys[i].t)
		{
			float u = (t - keys[i - 1].t) / (keys[i].t - keys[i - 1].t);
			u = u * u * (3 - 2 * u);   // smoothstep
			return keys[i - 1].degrees + (keys[i].degrees - keys[i - 1].degrees) * u;
		}
	return keys.back().degrees;
}

// Holding the device tilted by `degrees` clockwise in the plane of the screen
static void SetTilt(float degrees)
{
	const float a = degrees * (float)PI / 180;
	M5.Imu.ax = -sinf(a);
	M5.Imu.ay = cosf(a);
}

class Runner
{
public:
	static const int FRAME_MS = 33;   // same as the sketch
	float Time() const { return frames * FRAME_MS / 1000.0f; }

	// Runs the sketch until `until` seconds, calling onFrame after each frame
	template <typename F> void Run(const std::vector<Key>& keys, const std::vector<Event>& events, float until, F onFrame)
	{
		while (Time() < until)
		{
			const float t = Time();
			for (auto& e : events)
				if (e.t >= t && e.t < t + FRAME_MS / 1000.0f)
				{
					SimButton& b = e.button == 'A' ? M5.BtnA : M5.BtnB;
					if (e.hold) b.Hold(); else b.Click();
					(e.button == 'A' ? lastA : lastB) = frames;
				}
			SetTilt(AngleAt(keys, t));
			loop();
			onFrame(frames, AngleAt(keys, t), frames - lastA < 8, frames - lastB < 8);
			frames++;
		}
	}

private:
	int frames = 0, lastA = -100, lastB = -100;
};

static void WritePpm(const std::string& path, int scale)
{
	FILE* f = fopen(path.c_str(), "wb");
	if (!f) { printf("Cannot write %s\n", path.c_str()); return; }
	const int w = M5.Display.w, h = M5.Display.h;
	fprintf(f, "P6\n%d %d\n255\n", w * scale, h * scale);
	for (int y = 0; y < h * scale; y++)
		for (int x = 0; x < w * scale; x++)
		{
			const uint32_t c = Rgb565To888(M5.Display.px[size_t(y / scale) * w + x / scale]);
			fputc(c >> 16, f); fputc((c >> 8) & 0xFF, f); fputc(c & 0xFF, f);
		}
	fclose(f);
	printf("Writing %s\n", path.c_str());
}

// ---------------------------------------------------------------------------

// Main demo: tilting the first scene, the attractors, then the pegboard upside down
static void RecordDemo(const std::string& folder)
{
	randomSeed(1);
	setup();

	const std::vector<Key> keys = {
		{ 0, 0 }, { 2.5f, 0 }, { 3.5f, 45 }, { 5.0f, 45 }, { 6.2f, -45 }, { 7.7f, -45 }, { 8.5f, 0 },
		{ 15.5f, 0 }, { 17.0f, 180 },
	};
	const std::vector<Event> events = { { 9.0f, 'A', true }, { 12.5f, 'B', false }, { 12.6f, 'B', false } };

	const int SIDE_PX = 2 * (int)ceilf(0.5f * sqrtf((float)DEVICE_W * DEVICE_W + (float)DEVICE_H * DEVICE_H)) + 4;
	Image frame(SIDE_PX, SIDE_PX), previous(SIDE_PX, SIDE_PX);

	GifWriter gif;
	const std::string path = folder + "/demo.gif";
	if (!gif.Open(path.c_str(), SIDE_PX, SIDE_PX, 1, colors.Rgb)) { printf("Cannot write %s\n", path.c_str()); return; }
	printf("Writing %s\n", path.c_str());

	const int EVERY = 3;   // record 1 of every 3 frames: 10 fps
	bool first = true;
	Runner runner;
	runner.Run(keys, events, 21.0f, [&](int n, float angle, bool pressA, bool pressB)
	{
		if (n % EVERY != 0) return;
		Rotate(DrawDevice(pressA, pressB), frame, angle);

		// Pixels that did not change are written as transparent
		std::vector<uint8_t> out(frame.Px);
		if (!first)
			for (size_t i = 0; i < out.size(); i++)
				if (frame.Px[i] == previous.Px[i]) out[i] = 0;
		gif.AddFrame(out, EVERY * Runner::FRAME_MS / 10, 0);
		previous = frame;
		first = false;
	});
	gif.Close();
}

// One screenshot per scene. All but the first are turned upside down and
// captured while the particles fall through the obstacles.
static void RecordScenes(const std::string& folder)
{
	for (int scene = 0; scene < Scenes::COUNT; scene++)
	{
		randomSeed(1);
		setup();

		std::vector<Event> events;
		for (int i = 0; i < scene; i++) events.push_back({ 0.1f * i, 'B', false });

		std::vector<Key> keys;
		float until;
		if (scene == 0)
		{
			events.push_back({ 1.0f, 'A', true });
			keys = { { 0, 0 }, { 2.0f, 0 }, { 3.0f, 30 } };
			until = 5.0f;
		}
		else
		{
			keys = { { 0, 0 }, { 6.0f, 0 }, { 7.0f, 180 } };
			until = 9.5f;
		}

		Runner runner;
		runner.Run(keys, events, until, [](int, float, bool, bool) {});
		WritePpm(folder + "/scene" + std::to_string(scene + 1) + ".ppm", 2);
	}
}

int main(int argc, char** argv)
{
	const std::string folder = argc > 1 ? argv[1] : ".";
	RecordDemo(folder);
	RecordScenes(folder);
	return 0;
}
