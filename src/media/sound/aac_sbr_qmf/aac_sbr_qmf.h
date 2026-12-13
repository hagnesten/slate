#pragma once

#include "media/sound/aac_sbr_state/aac_sbr_state.h"

namespace media {
	struct sbr_transform {
		bool ready = false;
		double cosines [ 64 ] [ 64 ] = { };
	};

	void sbr_transform_prepare ( sbr_transform& into );

	void sbr_half_inverse ( const sbr_transform& with, const float* in, float* out, double scale );

	void sbr_analysis ( const sbr_transform& with, const float* in, float* x, float* z, float w [ 32 ] [ 32 ] [ 2 ] );

	void sbr_synthesis ( const sbr_transform& with, float* out, float x [ 2 ] [ 38 ] [ 64 ], float buffer [ 2 ] [ 64 ], float* v0, int32_t& offset );
}