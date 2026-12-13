#pragma once

#include "media/sound/opus_range/opus_range.h"

namespace media {
	constexpr int32_t celt_spread_none = 0;

	constexpr int32_t celt_spread_light = 1;

	constexpr int32_t celt_spread_normal = 2;

	constexpr int32_t celt_spread_aggressive = 3;

	struct celt_band_context {
		opus_range* range = nullptr;
		int32_t band = 0;
		int32_t intensity = 0;
		int32_t spread = 0;
		int32_t tf_change = 0;
		int32_t remaining_bits = 0;
		uint32_t seed = 0;
		bool disable_inverse = false;
		bool avoid_split_noise = false;
	};

	struct celt_split {
		bool inverse = false;
		int32_t mid = 0;
		int32_t side = 0;
		int32_t delta = 0;
		int32_t theta = 0;
		int32_t spent = 0;
	};

	struct celt_band_request {
		int32_t start = 0;
		int32_t end = 0;
		int32_t coded_bands = 0;
		int32_t lm = 0;
		bool short_blocks = false;
		int32_t spread = 0;
		int32_t dual_stereo = 0;
		int32_t intensity = 0;
		int32_t total_bits = 0;
		int32_t balance = 0;
		bool disable_inverse = false;
		const int32_t* tf = nullptr;
		const int32_t* pulses = nullptr;
	};

	uint32_t celt_random ( uint32_t seed );

	int32_t celt_fraction ( int32_t a, int32_t b );

	float celt_cosine_norm ( float x );

	void celt_hybrid_folding ( float* norm, float* norm2, int32_t start, int32_t m, bool dual_stereo );

	int32_t celt_cosine ( int32_t x );

	int32_t celt_log2_tangent ( int32_t sine, int32_t cosine );

	uint32_t celt_integer_root ( uint32_t value );

	float celt_exp2 ( float value );

	float celt_inner ( const float* x, const float* y, int32_t count );

	void celt_renormalise ( float* x, int32_t count, float gain );

	float celt_pulses_decode ( opus_range& from, int32_t* y, int32_t n, int32_t k );

	void celt_rotation ( float* x, int32_t length, int32_t direction, int32_t stride, int32_t k, int32_t spread );

	uint32_t celt_unquantize ( opus_range& from, float* x, int32_t n, int32_t k, int32_t spread, int32_t blocks, float gain );

	void celt_haar ( float* x, int32_t n0, int32_t stride );

	void celt_deinterleave ( float* x, int32_t n0, int32_t stride, bool hadamard );

	void celt_interleave ( float* x, int32_t n0, int32_t stride, bool hadamard );

	int32_t celt_theta_steps ( int32_t n, int32_t b, int32_t offset, int32_t cap, bool stereo );

	void celt_theta ( celt_band_context& context, celt_split& split, int32_t n, int32_t& b, int32_t blocks, int32_t blocks0, int32_t lm, bool stereo, int32_t& fill );

	uint32_t celt_band_single ( celt_band_context& context, float* x, float* y, float* lowband_out );

	uint32_t celt_partition ( celt_band_context& context, float* x, int32_t n, int32_t b, int32_t blocks, float* lowband, int32_t lm, float gain, int32_t fill );

	uint32_t celt_band ( celt_band_context& context, float* x, int32_t n, int32_t b, int32_t blocks, float* lowband, int32_t lm, float* lowband_out, float gain, float* scratch, int32_t fill );

	void celt_stereo_merge ( float* x, float* y, float mid, int32_t n );

	uint32_t celt_band_stereo ( celt_band_context& context, float* x, float* y, int32_t n, int32_t b, int32_t blocks, float* lowband, int32_t lm, float* lowband_out, float* scratch, int32_t fill );

	void celt_all_bands ( opus_range& from, const celt_band_request& request, float* x, float* y, uint8_t* collapse, uint32_t& seed );

	void celt_anti_collapse ( float* x, const uint8_t* collapse, int32_t lm, int32_t channels, int32_t size, int32_t start, int32_t end, const float* energy, const float* previous1, const float* previous2, const int32_t* pulses, uint32_t seed );

	void celt_denormalise ( const float* x, float* frequencies, const float* energy, int32_t start, int32_t end, int32_t m, bool silence );
}