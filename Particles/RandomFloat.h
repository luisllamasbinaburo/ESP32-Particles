/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

Licensed under the GNU Affero General Public License v3.0. See LICENSE.
****************************************************/

#pragma once

#include <Arduino.h>

// Uniform random float in [min, max)
inline float RandomFloat(float min, float max)
{
	return min + (max - min) * (random(10000) / 10000.0f);
}
