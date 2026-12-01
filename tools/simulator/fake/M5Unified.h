// Just enough of M5Unified to run the sketch on a PC: a StickC Plus sized
// display, an off-screen canvas, the IMU and buttons A and B, all driven by
// the script in main.cpp.
#pragma once

#include "Arduino.h"

#include <algorithm>
#include <vector>

enum : uint16_t { TFT_BLACK = 0x0000, TFT_WHITE = 0xFFFF };

// Frame buffer with the drawing primitives the sketch uses
class SimGfx
{
public:
	int w = 0, h = 0;
	std::vector<uint16_t> px;

	int width() const { return w; }
	int height() const { return h; }
	void resize(int W, int H) { w = W; h = H; px.assign(size_t(W) * H, 0); }

	void drawPixel(int x, int y, uint16_t c) { if (x >= 0 && y >= 0 && x < w && y < h) px[size_t(y) * w + x] = c; }
	void fillScreen(uint16_t c) { std::fill(px.begin(), px.end(), c); }
	void drawFastHLine(int x, int y, int len, uint16_t c) { for (int i = 0; i < len; i++) drawPixel(x + i, y, c); }
	void drawFastVLine(int x, int y, int len, uint16_t c) { for (int i = 0; i < len; i++) drawPixel(x, y + i, c); }

	// Midpoint circle, as in Adafruit_GFX / TFT_eSPI
	void drawCircle(int x0, int y0, int r, uint16_t c)
	{
		int f = 1 - r, ddx = 1, ddy = -2 * r, x = 0, y = r;
		drawPixel(x0, y0 + r, c); drawPixel(x0, y0 - r, c); drawPixel(x0 + r, y0, c); drawPixel(x0 - r, y0, c);
		while (x < y)
		{
			if (f >= 0) { y--; ddy += 2; f += ddy; }
			x++; ddx += 2; f += ddx;
			drawPixel(x0 + x, y0 + y, c); drawPixel(x0 - x, y0 + y, c); drawPixel(x0 + x, y0 - y, c); drawPixel(x0 - x, y0 - y, c);
			drawPixel(x0 + y, y0 + x, c); drawPixel(x0 - y, y0 + x, c); drawPixel(x0 + y, y0 - x, c); drawPixel(x0 - y, y0 - x, c);
		}
	}

	void fillCircle(int x0, int y0, int r, uint16_t c)
	{
		for (int y = -r; y <= r; y++)
			for (int x = -r; x <= r; x++)
				if (x * x + y * y <= r * r + r) drawPixel(x0 + x, y0 + y, c);
	}
};

class SimDisplay : public SimGfx
{
public:
	void setRotation(uint8_t r) { resize((r & 1) ? 240 : 135, (r & 1) ? 135 : 240); }   // StickC Plus
};

class M5Canvas : public SimGfx
{
public:
	explicit M5Canvas(SimDisplay* parent) : _parent(parent) {}
	void setColorDepth(int) {}
	void* createSprite(int W, int H) { resize(W, H); return px.data(); }
	void pushSprite(int x, int y)
	{
		for (int j = 0; j < h; j++)
			for (int i = 0; i < w; i++) _parent->drawPixel(x + i, y + j, px[size_t(j) * w + i]);
		Frames++;
	}
	int Frames = 0;

private:
	SimDisplay* _parent;
};

// Buttons only report the events the sketch reads. The script queues them with
// Click() / Hold() and they are true during the next M5.update() only.
struct SimButton
{
	bool clickQueued = false, holdQueued = false;
	bool clicked = false, held = false;

	void Click() { clickQueued = true; }
	void Hold() { holdQueued = true; }

	bool wasClicked() const { return clicked; }
	bool wasHold() const { return held; }

	void update() { clicked = clickQueued; held = holdQueued; clickQueued = holdQueued = false; }
};

struct SimImu
{
	float ax = 0, ay = 1, az = 0;   // upright, screen facing the user
	bool getAccel(float* x, float* y, float* z) { *x = ax; *y = ay; *z = az; return true; }
};

struct SimConfig {};

struct SimM5
{
	SimDisplay Display;
	SimImu Imu;
	SimButton BtnA, BtnB;

	SimConfig config() { return {}; }
	void begin(SimConfig) { Display.setRotation(0); }
	void update() { BtnA.update(); BtnB.update(); }
};

inline SimM5 M5;
