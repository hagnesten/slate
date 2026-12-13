#pragma once

#include "base/types/types.h"

namespace media {
	constexpr int32_t ps_max_envelopes = 5;

	constexpr int32_t ps_max_parameters = 34;

	constexpr int32_t ps_max_phase = 17;

	constexpr int32_t ps_max_bands = 91;

	constexpr int32_t ps_allpass_bands = 50;

	constexpr int32_t ps_slots = 32;

	constexpr int32_t ps_max_delay = 14;

	constexpr int32_t ps_links = 3;

	constexpr int32_t ps_link_delay = 5;

	struct ps_state {
		bool start = false;
		bool enable_iid = false;
		int32_t iid_quant = 0;
		int32_t nr_iid = 0;
		int32_t nr_phase = 0;
		bool enable_icc = false;
		int32_t icc_mode = 0;
		int32_t nr_icc = 0;
		bool enable_ext = false;
		int32_t frame_class = 0;
		int32_t num_env_old = 0;
		int32_t num_env = 0;
		bool enable_phase = false;
		int32_t border [ ps_max_envelopes + 1 ] = { };
		int8_t iid [ ps_max_envelopes ] [ ps_max_parameters ] = { };
		int8_t icc [ ps_max_envelopes ] [ ps_max_parameters ] = { };
		int8_t ipd [ ps_max_envelopes ] [ ps_max_parameters ] = { };
		int8_t opd [ ps_max_envelopes ] [ ps_max_parameters ] = { };
		bool is34 = false;
		bool is34_old = false;
		float input [ 5 ] [ 44 ] [ 2 ] = { };
		float delay [ ps_max_bands ] [ ps_slots + ps_max_delay ] [ 2 ] = { };
		float allpass [ ps_allpass_bands ] [ ps_links ] [ ps_slots + ps_link_delay ] [ 2 ] = { };
		float peak_decay [ ps_max_parameters ] = { };
		float power_smooth [ ps_max_parameters ] = { };
		float peak_smooth [ ps_max_parameters ] = { };
		float h11 [ 2 ] [ ps_max_envelopes + 1 ] [ ps_max_parameters ] = { };
		float h12 [ 2 ] [ ps_max_envelopes + 1 ] [ ps_max_parameters ] = { };
		float h21 [ 2 ] [ ps_max_envelopes + 1 ] [ ps_max_parameters ] = { };
		float h22 [ 2 ] [ ps_max_envelopes + 1 ] [ ps_max_parameters ] = { };
		float left [ ps_max_bands ] [ ps_slots ] [ 2 ] = { };
		float right [ ps_max_bands ] [ ps_slots ] [ 2 ] = { };
		int8_t opd_history [ ps_max_phase ] = { };
		int8_t ipd_history [ ps_max_phase ] = { };
	};
}