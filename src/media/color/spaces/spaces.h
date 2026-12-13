#pragma once

#include "base/types/types.h"

namespace media {
	enum class curve : int32_t {
		LINEAR,
		SRGB,
		GAMMA22,
		GAMMA24,
		PQ,
		HLG,
		LOGC3,
		SLOG3,
		VLOG,
		ACESCCT,
		COUNT
	};

	enum class gamut : int32_t {
		REC709,
		REC2020,
		P3,
		AP1,
		AP0,
		SGAMUT3,
		VGAMUT,
		AWG3,
		COUNT
	};

	struct gamut_info {
		float xy [ 8 ];
	};

	struct space_info {
		const char* name;
		const char* title;
		gamut primaries;
		curve transfer;
		bool working;
	};

	constexpr int32_t space_count = 16;

	extern const gamut_info gamuts [ static_cast < int32_t > ( gamut::COUNT ) ];

	extern const space_info spaces [ space_count ];

	int32_t space_find ( const char* name );

	float curve_decode ( curve which, float value );

	float curve_encode ( curve which, float value );

	void gamut_to_xyz ( gamut which, float* out );

	void gamut_convert ( gamut from, gamut to, float* out );
}