#pragma once

#include "fx/catalog/catalog.h"
#include "draw/blend/blend.h"
#include "base/writer/writer.h"

namespace fx {
	constexpr int32_t blend_pick_count = 13;

	constexpr int32_t shade_joined_room = 64;

	extern const char* const blend_pick_shade;

	extern base::writer shade_joined [ shade_joined_room ];

	extern int32_t shade_joined_count;

	const char* shade_join ( const char* first, const char* second, const char* third );

	draw::blend_mode blend_pick_mode ( int32_t pick );

	int32_t blend_pick_index ( float value );

	void blend_pick_over ( float* pixel, const float* top, float alpha, int32_t pick );

	void plain_color ( const float* encoded, float* out );
}