/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

// Minimal 2D vector, used both for positions and for velocities.
#pragma once

#include <math.h>

struct Vector2D
{
	float X = 0;
	float Y = 0;

	Vector2D() = default;
	Vector2D(float x, float y) : X(x), Y(y) {}

	Vector2D operator+(const Vector2D& v) const { return { X + v.X, Y + v.Y }; }
	Vector2D operator-(const Vector2D& v) const { return { X - v.X, Y - v.Y }; }
	Vector2D operator*(float f) const { return { X * f, Y * f }; }
	Vector2D operator-() const { return { -X, -Y }; }

	Vector2D& operator+=(const Vector2D& v) { X += v.X; Y += v.Y; return *this; }
	Vector2D& operator-=(const Vector2D& v) { X -= v.X; Y -= v.Y; return *this; }
	Vector2D& operator*=(float f) { X *= f; Y *= f; return *this; }

	float Dot(const Vector2D& v) const { return X * v.X + Y * v.Y; }
	float LengthSquared() const { return X * X + Y * Y; }
	float Length() const { return sqrtf(LengthSquared()); }
};
