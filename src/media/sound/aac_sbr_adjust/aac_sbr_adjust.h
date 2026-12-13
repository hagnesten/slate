#pragma once

#include "media/sound/aac_sbr_state/aac_sbr_state.h"

namespace media {
	float sbr_power_of_two ( int32_t exponent );

	void sbr_dequant ( sbr_state& sbr, int32_t element );

	void sbr_autocorrelate ( const float x [ 40 ] [ 2 ], float phi [ 3 ] [ 2 ] [ 2 ] );

	void sbr_inverse_filter ( sbr_state& sbr );

	void sbr_chirp ( const sbr_state& sbr, sbr_channel& channel );

	void sbr_low_generate ( sbr_state& sbr, const float w [ 2 ] [ 32 ] [ 32 ] [ 2 ], int32_t buffer );

	bool sbr_high_generate ( sbr_state& sbr, const sbr_channel& channel );

	void sbr_build_x ( sbr_state& sbr, float x [ 2 ] [ 38 ] [ 64 ], const float y0 [ 38 ] [ 64 ] [ 2 ], const float y1 [ 38 ] [ 64 ] [ 2 ], int32_t index );

	bool sbr_mapping ( sbr_state& sbr, sbr_channel& channel );

	void sbr_estimate ( sbr_state& sbr, const sbr_channel& channel );

	void sbr_gains ( sbr_state& sbr, const sbr_channel& channel );

	void sbr_apply_noise ( float y [ 64 ] [ 2 ], const float* s_m, const float* q_filt, int32_t noise, float sign0, float sign1, int32_t m_max );

	void sbr_assemble ( sbr_state& sbr, sbr_channel& channel, float y [ 38 ] [ 64 ] [ 2 ] );
}