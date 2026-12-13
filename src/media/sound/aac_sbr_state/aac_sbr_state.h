#pragma once

#include "base/list/list.h"
#include "media/sound/aac_ps_state/aac_ps_state.h"

namespace media {
	struct sbr_books {
		bool ready = false;
		base::list < int32_t > sbr [ 10 ];
		base::list < int32_t > sbr_values [ 10 ];
		base::list < int32_t > ps [ 10 ];
		base::list < int32_t > ps_values [ 10 ];
	};

	constexpr int32_t sbr_synthesis_size = ( 1280 - 128 ) * 2;

	constexpr int32_t sbr_fixfix = 0;

	constexpr int32_t sbr_fixvar = 1;

	constexpr int32_t sbr_varfix = 2;

	constexpr int32_t sbr_varvar = 3;

	struct sbr_spectrum {
		int32_t start_freq = -1;
		int32_t stop_freq = -1;
		int32_t xover_band = -1;
		int32_t freq_scale = -1;
		int32_t alter_scale = -1;
		int32_t noise_bands = -1;
	};

	struct sbr_channel {
		int32_t frame_class = 0;
		int32_t add_harmonic_flag = 0;
		int32_t num_env = 0;
		uint8_t freq_res [ 9 ] = { };
		int32_t num_noise = 0;
		uint8_t df_env [ 9 ] = { };
		uint8_t df_noise [ 2 ] = { };
		uint8_t invf_mode [ 2 ] [ 5 ] = { };
		uint8_t add_harmonic [ 48 ] = { };
		int32_t amp_res = 0;
		float synthesis [ sbr_synthesis_size ] = { };
		float analysis [ 1312 ] = { };
		int32_t synthesis_offset = sbr_synthesis_size - ( 1280 - 128 );
		int32_t e_a [ 2 ] = { };
		float bw [ 5 ] = { };
		float w [ 2 ] [ 32 ] [ 32 ] [ 2 ] = { };
		int32_t y_pos = 0;
		float y [ 2 ] [ 38 ] [ 64 ] [ 2 ] = { };
		float g_temp [ 42 ] [ 48 ] = { };
		float q_temp [ 42 ] [ 48 ] = { };
		uint8_t s_indexmapped [ 9 ] [ 48 ] = { };
		uint8_t env_q [ 9 ] [ 48 ] = { };
		float env [ 9 ] [ 48 ] = { };
		uint8_t noise_q [ 3 ] [ 5 ] = { };
		float noise [ 3 ] [ 5 ] = { };
		uint8_t t_env [ 9 ] = { };
		uint8_t t_env_old = 0;
		uint8_t t_q [ 3 ] = { };
		uint32_t index_noise = 0;
		uint32_t index_sine = 0;
	};

	struct sbr_state {
		int32_t sample_rate = 0;
		bool start = false;
		bool ready = false;
		int32_t element = 0;
		bool reset = false;
		sbr_spectrum spectrum;
		int32_t amp_res_header = 0;
		int32_t limiter_bands = 0;
		int32_t limiter_gains = 0;
		int32_t interpol_freq = 0;
		int32_t smoothing_mode = 0;
		int32_t coupling = 0;
		int32_t k [ 5 ] = { };
		int32_t kx [ 2 ] = { };
		int32_t m [ 2 ] = { };
		bool pushed = false;
		int32_t n_master = 0;
		sbr_channel data [ 2 ];
		int32_t n [ 2 ] = { };
		int32_t n_q = 0;
		int32_t n_lim = 0;
		uint16_t f_master [ 49 ] = { };
		uint16_t f_low [ 25 ] = { };
		uint16_t f_high [ 49 ] = { };
		uint16_t f_noise [ 6 ] = { };
		uint16_t f_lim [ 30 ] = { };
		int32_t num_patches = 0;
		uint8_t patch_count [ 6 ] = { };
		uint8_t patch_start [ 6 ] = { };
		float x_low [ 32 ] [ 40 ] [ 2 ] = { };
		float x_high [ 64 ] [ 40 ] [ 2 ] = { };
		float x [ 2 ] [ 2 ] [ 38 ] [ 64 ] = { };
		float alpha0 [ 64 ] [ 2 ] = { };
		float alpha1 [ 64 ] [ 2 ] = { };
		float e_origmapped [ 8 ] [ 48 ] = { };
		float q_mapped [ 8 ] [ 48 ] = { };
		uint8_t s_mapped [ 8 ] [ 48 ] = { };
		float e_curr [ 8 ] [ 48 ] = { };
		float q_m [ 8 ] [ 48 ] = { };
		float s_m [ 8 ] [ 48 ] = { };
		float gain [ 8 ] [ 48 ] = { };
		float scratch [ 5 ] [ 64 ] = { };
		bool parametric = false;
		ps_state ps;
	};
}