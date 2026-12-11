#pragma once

#include "base/types/types.h"

namespace draw {
	enum class blend_mode : int32_t {
		NORMAL,
		DISSOLVE,
		DANCING_DISSOLVE,
		DARKEN,
		MULTIPLY,
		COLOR_BURN,
		CLASSIC_COLOR_BURN,
		LINEAR_BURN,
		DARKER_COLOR,
		ADD,
		LIGHTEN,
		SCREEN,
		COLOR_DODGE,
		CLASSIC_COLOR_DODGE,
		LINEAR_DODGE,
		LIGHTER_COLOR,
		OVERLAY,
		SOFT_LIGHT,
		HARD_LIGHT,
		LINEAR_LIGHT,
		VIVID_LIGHT,
		PIN_LIGHT,
		HARD_MIX,
		DIFFERENCE,
		CLASSIC_DIFFERENCE,
		EXCLUSION,
		SUBTRACT,
		DIVIDE,
		HUE,
		SATURATION,
		COLOR,
		LUMINOSITY,
		STENCIL_ALPHA,
		STENCIL_LUMA,
		SILHOUETTE_ALPHA,
		SILHOUETTE_LUMA,
		ALPHA_ADD,
		LUMINESCENT_PREMUL,
		COUNT
	};

	constexpr int32_t blend_count = static_cast < int32_t > ( blend_mode::COUNT );

	extern const char* const blend_names [ blend_count ];

	int32_t blend_from ( const char* name );

	float blend_luma ( const float* rgb );

	float blend_spread ( const float* rgb );

	void blend_set_luma ( float* rgb, float luma );

	void blend_set_spread ( float* rgb, float spread );

	float blend_channel ( blend_mode mode, float under, float over );

	void blend_color ( blend_mode mode, const float* under, const float* over, float* out );

	float blend_noise ( uint32_t x, uint32_t y, uint32_t seed );

	void blend_over ( float* pixel, const float* over, float alpha, blend_mode mode, uint32_t x, uint32_t y, uint32_t seed );
}