#include "media/sound/opus_celt_bands/opus_celt_bands.h"
#include "media/sound/opus_celt_tables/opus_celt_tables.h"
#include "media/sound/opus_celt_allocation/opus_celt_allocation.h"
#include "base/math/math.h"

uint32_t media::celt_random ( uint32_t seed ) {
	return 1664525u * seed + 1013904223u;
}

int32_t media::celt_fraction ( int32_t a, int32_t b ) {
	return ( 16384 + static_cast < int32_t > ( static_cast < int16_t > ( a ) ) * static_cast < int32_t > ( static_cast < int16_t > ( b ) ) ) >> 15;
}

float media::celt_cosine_norm ( float x ) {
	float scale = 0.5f * 3.141592653f;
	float angle = scale * x;

	return static_cast < float > ( base::cosine_wide ( static_cast < double > ( angle ) ) );
}

int32_t media::celt_cosine ( int32_t x ) {
	int32_t square = ( 4096 + x * x ) >> 13;
	int16_t value = static_cast < int16_t > ( square );

	value = static_cast < int16_t > ( ( 32767 - value ) + celt_fraction ( value, -7651 + celt_fraction ( value, 8277 + celt_fraction ( -626, value ) ) ) );

	return 1 + value;
}

int32_t media::celt_log2_tangent ( int32_t sine, int32_t cosine ) {
	int32_t lc = opus_log2 ( static_cast < uint32_t > ( cosine ) );
	int32_t ls = opus_log2 ( static_cast < uint32_t > ( sine ) );

	cosine <<= 15 - lc;
	sine <<= 15 - ls;

	return ( ls - lc ) * ( 1 << 11 ) + celt_fraction ( sine, celt_fraction ( sine, -2597 ) + 7932 ) - celt_fraction ( cosine, celt_fraction ( cosine, -2597 ) + 7932 );
}

uint32_t media::celt_integer_root ( uint32_t value ) {
	uint32_t g = 0;
	int32_t shift = ( opus_log2 ( value ) - 1 ) >> 1;
	uint32_t b = 1u << shift;

	do {
		uint32_t t = ( ( g << 1 ) + b ) << shift;

		if ( t <= value ) {
			g += b;
			value -= t;
		}

		b >>= 1;
		shift--;
	} while ( shift >= 0 );

	return g;
}

float media::celt_exp2 ( float value ) {
	return static_cast < float > ( base::exponent_wide ( 0.6931471805599453094 * static_cast < double > ( value ) ) );
}

float media::celt_inner ( const float* x, const float* y, int32_t count ) {
	float sum = 0.0f;

	for ( int32_t i = 0; i < count; i++ )
		sum += x [ i ] * y [ i ];

	return sum;
}

void media::celt_renormalise ( float* x, int32_t count, float gain ) {
	float energy = 1e-15f + celt_inner ( x, x, count );
	float g = 1.0f / base::root ( energy ) * gain;

	for ( int32_t i = 0; i < count; i++ )
		x [ i ] = g * x [ i ];
}

float media::celt_pulses_decode ( opus_range& from, int32_t* y, int32_t n, int32_t k ) {
	uint32_t u [ 260 ] = { };
	uint32_t length = static_cast < uint32_t > ( k ) + 2u;

	u [ 0 ] = 0;
	u [ 1 ] = 1;

	for ( uint32_t j = 2; j < length; j++ )
		u [ j ] = ( j << 1 ) - 1u;

	for ( int32_t row = 2; row < n; row++ ) {
		uint32_t carry = 1;
		uint32_t* line = u + 1;
		uint32_t span = static_cast < uint32_t > ( k ) + 1u;
		uint32_t j = 1;

		do {
			uint32_t next = line [ j ] + line [ j - 1 ] + carry;

			line [ j - 1 ] = carry;
			carry = next;
		} while ( ++j < span );

		line [ j - 1 ] = carry;
	}

	uint32_t index = opus_range_uint ( from, u [ k ] + u [ k + 1 ] );
	float energy = 0.0f;

	for ( int32_t j = 0; j < n; j++ ) {
		uint32_t p = u [ k + 1 ];
		int32_t sign = index >= p ? -1 : 0;

		index -= p & static_cast < uint32_t > ( sign );

		int32_t value = k;

		p = u [ k ];

		while ( p > index )
			p = u [ --k ];

		index -= p;
		value -= k;

		int16_t signed_value = static_cast < int16_t > ( ( value + sign ) ^ sign );

		y [ j ] = signed_value;
		energy += static_cast < float > ( signed_value ) * static_cast < float > ( signed_value );

		uint32_t carry = 0;
		uint32_t span = static_cast < uint32_t > ( k ) + 2u;
		uint32_t i = 1;

		do {
			uint32_t next = u [ i ] - u [ i - 1 ] - carry;

			u [ i - 1 ] = carry;
			carry = next;
		} while ( ++i < span );

		u [ i - 1 ] = carry;
	}

	return energy;
}

void media::celt_rotation ( float* x, int32_t length, int32_t direction, int32_t stride, int32_t k, int32_t spread ) {
	if ( 2 * k >= length || spread == celt_spread_none )
		return;

	int32_t factor = celt_spread_factor [ spread - 1 ];
	float gain = static_cast < float > ( length ) / static_cast < float > ( length + factor * k );
	float theta = 0.5f * ( gain * gain );
	float c = celt_cosine_norm ( theta );
	float s = celt_cosine_norm ( 1.0f - theta );
	int32_t stride2 = 0;

	if ( length >= 8 * stride ) {
		stride2 = 1;

		while ( ( stride2 * stride2 + stride2 ) * stride + ( stride >> 2 ) < length )
			stride2++;
	}

	length /= stride;

	for ( int32_t i = 0; i < stride; i++ ) {
		float* part = x + i * length;
		float passes_c [ 2 ] = { };
		float passes_s [ 2 ] = { };
		int32_t passes_stride [ 2 ] = { };
		int32_t passes = 0;

		if ( direction < 0 ) {
			if ( stride2 ) {
				passes_c [ passes ] = s;
				passes_s [ passes ] = c;
				passes_stride [ passes++ ] = stride2;
			}

			passes_c [ passes ] = c;
			passes_s [ passes ] = s;
			passes_stride [ passes++ ] = 1;
		}
		else {
			passes_c [ passes ] = c;
			passes_s [ passes ] = -s;
			passes_stride [ passes++ ] = 1;

			if ( stride2 ) {
				passes_c [ passes ] = s;
				passes_s [ passes ] = -c;
				passes_stride [ passes++ ] = stride2;
			}
		}

		for ( int32_t pass = 0; pass < passes; pass++ ) {
			float pc = passes_c [ pass ];
			float ps = passes_s [ pass ];
			float ms = -ps;
			int32_t step = passes_stride [ pass ];
			float* at = part;

			for ( int32_t j = 0; j < length - step; j++ ) {
				float x1 = at [ 0 ];
				float x2 = at [ step ];

				at [ step ] = pc * x2 + ps * x1;
				*at++ = pc * x1 + ms * x2;
			}

			at = part + length - 2 * step - 1;

			for ( int32_t j = length - 2 * step - 1; j >= 0; j-- ) {
				float x1 = at [ 0 ];
				float x2 = at [ step ];

				at [ step ] = pc * x2 + ps * x1;
				*at-- = pc * x1 + ms * x2;
			}
		}
	}
}

uint32_t media::celt_unquantize ( opus_range& from, float* x, int32_t n, int32_t k, int32_t spread, int32_t blocks, float gain ) {
	int32_t y [ 176 ] = { };
	float energy = celt_pulses_decode ( from, y, n, k );
	float g = 1.0f / base::root ( energy ) * gain;

	for ( int32_t i = 0; i < n; i++ )
		x [ i ] = g * static_cast < float > ( y [ i ] );

	celt_rotation ( x, n, -1, blocks, k, spread );

	if ( blocks <= 1 )
		return 1;

	int32_t n0 = n / blocks;
	uint32_t mask = 0;

	for ( int32_t i = 0; i < blocks; i++ ) {
		int32_t any = 0;

		for ( int32_t j = 0; j < n0; j++ )
			any |= y [ i * n0 + j ];

		mask |= static_cast < uint32_t > ( any != 0 ? 1 : 0 ) << i;
	}

	return mask;
}

void media::celt_haar ( float* x, int32_t n0, int32_t stride ) {
	n0 >>= 1;

	for ( int32_t i = 0; i < stride; i++ )
		for ( int32_t j = 0; j < n0; j++ ) {
			float a = 0.70710678f * x [ stride * 2 * j + i ];
			float b = 0.70710678f * x [ stride * ( 2 * j + 1 ) + i ];

			x [ stride * 2 * j + i ] = a + b;
			x [ stride * ( 2 * j + 1 ) + i ] = a - b;
		}
}

void media::celt_deinterleave ( float* x, int32_t n0, int32_t stride, bool hadamard ) {
	float temporary [ 176 ] = { };
	int32_t n = n0 * stride;
	const int32_t* order = celt_ordery + stride - 2;

	for ( int32_t i = 0; i < stride; i++ )
		for ( int32_t j = 0; j < n0; j++ )
			temporary [ ( hadamard ? order [ i ] : i ) * n0 + j ] = x [ j * stride + i ];

	for ( int32_t i = 0; i < n; i++ )
		x [ i ] = temporary [ i ];
}

void media::celt_interleave ( float* x, int32_t n0, int32_t stride, bool hadamard ) {
	float temporary [ 176 ] = { };
	int32_t n = n0 * stride;
	const int32_t* order = celt_ordery + stride - 2;

	for ( int32_t i = 0; i < stride; i++ )
		for ( int32_t j = 0; j < n0; j++ )
			temporary [ j * stride + i ] = x [ ( hadamard ? order [ i ] : i ) * n0 + j ];

	for ( int32_t i = 0; i < n; i++ )
		x [ i ] = temporary [ i ];
}

int32_t media::celt_theta_steps ( int32_t n, int32_t b, int32_t offset, int32_t cap, bool stereo ) {
	int32_t n2 = 2 * n - 1;

	if ( stereo && n == 2 )
		n2--;

	int32_t qb = ( b + n2 * offset ) / n2;

	qb = base::least ( b - cap - ( 4 << opus_bit_resolution ), qb );
	qb = base::least ( 8 << opus_bit_resolution, qb );

	if ( qb < ( 1 << opus_bit_resolution >> 1 ) )
		return 1;

	int32_t qn = celt_qn_steps [ qb & 7 ] >> ( 14 - ( qb >> opus_bit_resolution ) );

	return ( qn + 1 ) >> 1 << 1;
}

void media::celt_theta ( celt_band_context& context, celt_split& split, int32_t n, int32_t& b, int32_t blocks, int32_t blocks0, int32_t lm, bool stereo, int32_t& fill ) {
	opus_range& from = *context.range;
	int32_t cap = celt_log_n [ context.band ] + lm * ( 1 << opus_bit_resolution );
	int32_t offset = ( cap >> 1 ) - ( stereo && n == 2 ? 16 : 4 );
	int32_t qn = celt_theta_steps ( n, b, offset, cap, stereo );
	int32_t theta = 0;
	bool inverse = false;

	if ( stereo && context.band >= context.intensity )
		qn = 1;

	int32_t tell = static_cast < int32_t > ( opus_range_tell_frac ( from ) );

	if ( qn != 1 ) {
		if ( stereo && n > 2 ) {
			int32_t p0 = 3;
			int32_t x0 = qn / 2;
			int32_t total = p0 * ( x0 + 1 ) + x0;
			int32_t symbol = static_cast < int32_t > ( opus_range_decode ( from, static_cast < uint32_t > ( total ) ) );
			int32_t x = symbol < ( x0 + 1 ) * p0 ? symbol / p0 : x0 + 1 + ( symbol - ( x0 + 1 ) * p0 );
			int32_t low = x <= x0 ? p0 * x : ( x - 1 - x0 ) + ( x0 + 1 ) * p0;
			int32_t high = x <= x0 ? p0 * ( x + 1 ) : ( x - x0 ) + ( x0 + 1 ) * p0;

			opus_range_update ( from, static_cast < uint32_t > ( low ), static_cast < uint32_t > ( high ), static_cast < uint32_t > ( total ) );
			theta = x;
		}
		else if ( blocks0 > 1 || stereo )
			theta = static_cast < int32_t > ( opus_range_uint ( from, static_cast < uint32_t > ( qn + 1 ) ) );
		else {
			int32_t half = qn >> 1;
			int32_t total = ( half + 1 ) * ( half + 1 );
			int32_t mark = static_cast < int32_t > ( opus_range_decode ( from, static_cast < uint32_t > ( total ) ) );
			int32_t size = 0;
			int32_t low = 0;

			if ( mark < ( half * ( half + 1 ) >> 1 ) ) {
				theta = ( static_cast < int32_t > ( celt_integer_root ( 8u * static_cast < uint32_t > ( mark ) + 1u ) ) - 1 ) >> 1;
				size = theta + 1;
				low = theta * ( theta + 1 ) >> 1;
			}
			else {
				theta = ( 2 * ( qn + 1 ) - static_cast < int32_t > ( celt_integer_root ( 8u * static_cast < uint32_t > ( total - mark - 1 ) + 1u ) ) ) >> 1;
				size = qn + 1 - theta;
				low = total - ( ( qn + 1 - theta ) * ( qn + 2 - theta ) >> 1 );
			}

			opus_range_update ( from, static_cast < uint32_t > ( low ), static_cast < uint32_t > ( low + size ), static_cast < uint32_t > ( total ) );
		}

		theta = theta * 16384 / qn;
	}
	else if ( stereo ) {
		if ( b > 2 << opus_bit_resolution && context.remaining_bits > 2 << opus_bit_resolution )
			inverse = opus_range_bit ( from, 2 ) != 0;

		if ( context.disable_inverse )
			inverse = false;

		theta = 0;
	}

	int32_t spent = static_cast < int32_t > ( opus_range_tell_frac ( from ) ) - tell;

	b -= spent;

	if ( theta == 0 ) {
		split.mid = 32767;
		split.side = 0;
		fill &= ( 1 << blocks ) - 1;
		split.delta = -16384;
	}
	else if ( theta == 16384 ) {
		split.mid = 0;
		split.side = 32767;
		fill &= ( ( 1 << blocks ) - 1 ) << blocks;
		split.delta = 16384;
	}
	else {
		split.mid = celt_cosine ( theta );
		split.side = celt_cosine ( 16384 - theta );
		split.delta = celt_fraction ( ( n - 1 ) << 7, celt_log2_tangent ( split.side, split.mid ) );
	}

	split.inverse = inverse;
	split.theta = theta;
	split.spent = spent;
}

uint32_t media::celt_band_single ( celt_band_context& context, float* x, float* y, float* lowband_out ) {
	float* at = x;
	int32_t count = y ? 2 : 1;

	for ( int32_t c = 0; c < count; c++ ) {
		int32_t sign = 0;

		if ( context.remaining_bits >= 1 << opus_bit_resolution ) {
			sign = static_cast < int32_t > ( opus_range_bits ( *context.range, 1 ) );
			context.remaining_bits -= 1 << opus_bit_resolution;
		}

		at [ 0 ] = sign ? -1.0f : 1.0f;
		at = y;
	}

	if ( lowband_out )
		lowband_out [ 0 ] = x [ 0 ];

	return 1;
}

uint32_t media::celt_partition ( celt_band_context& context, float* x, int32_t n, int32_t b, int32_t blocks, float* lowband, int32_t lm, float gain, int32_t fill ) {
	const uint8_t* cache = celt_pulse_cache ( context.band, lm );
	int32_t blocks0 = blocks;
	uint32_t mask = 0;

	if ( lm != -1 && b > cache [ cache [ 0 ] ] + 12 && n > 2 ) {
		celt_split split;

		n >>= 1;

		float* y = x + n;

		lm -= 1;

		if ( blocks == 1 )
			fill = ( fill & 1 ) | ( fill << 1 );

		blocks = ( blocks + 1 ) >> 1;
		celt_theta ( context, split, n, b, blocks, blocks0, lm, false, fill );

		float mid = ( 1.0f / 32768.0f ) * static_cast < float > ( split.mid );
		float side = ( 1.0f / 32768.0f ) * static_cast < float > ( split.side );
		int32_t delta = split.delta;

		if ( blocks0 > 1 && ( split.theta & 0x3fff ) ) {
			if ( split.theta > 8192 )
				delta -= delta >> ( 4 - lm );
			else
				delta = base::least ( 0, delta + ( n << opus_bit_resolution >> ( 5 - lm ) ) );
		}

		int32_t mbits = base::most ( 0, base::least ( b, ( b - delta ) / 2 ) );
		int32_t sbits = b - mbits;

		context.remaining_bits -= split.spent;

		float* next_lowband = lowband ? lowband + n : nullptr;
		int32_t rebalance = context.remaining_bits;

		if ( mbits >= sbits ) {
			mask = celt_partition ( context, x, n, mbits, blocks, lowband, lm, gain * mid, fill );
			rebalance = mbits - ( rebalance - context.remaining_bits );

			if ( rebalance > 3 << opus_bit_resolution && split.theta != 0 )
				sbits += rebalance - ( 3 << opus_bit_resolution );

			mask |= celt_partition ( context, y, n, sbits, blocks, next_lowband, lm, gain * side, fill >> blocks ) << ( blocks0 >> 1 );
		}
		else {
			mask = celt_partition ( context, y, n, sbits, blocks, next_lowband, lm, gain * side, fill >> blocks ) << ( blocks0 >> 1 );
			rebalance = sbits - ( rebalance - context.remaining_bits );

			if ( rebalance > 3 << opus_bit_resolution && split.theta != 16384 )
				mbits += rebalance - ( 3 << opus_bit_resolution );

			mask |= celt_partition ( context, x, n, mbits, blocks, lowband, lm, gain * mid, fill );
		}

		return mask;
	}

	int32_t q = celt_bits_to_pulses ( context.band, lm, b );
	int32_t bits = celt_pulses_to_bits ( context.band, lm, q );

	context.remaining_bits -= bits;

	while ( context.remaining_bits < 0 && q > 0 ) {
		context.remaining_bits += bits;
		q--;
		bits = celt_pulses_to_bits ( context.band, lm, q );
		context.remaining_bits -= bits;
	}

	if ( q != 0 )
		return celt_unquantize ( *context.range, x, n, celt_pulse_count ( q ), context.spread, blocks, gain );

	uint32_t all = ( 1u << blocks ) - 1u;

	fill &= static_cast < int32_t > ( all );

	if ( !fill ) {
		for ( int32_t j = 0; j < n; j++ )
			x [ j ] = 0.0f;

		return 0;
	}

	if ( !lowband ) {
		for ( int32_t j = 0; j < n; j++ ) {
			context.seed = celt_random ( context.seed );
			x [ j ] = static_cast < float > ( static_cast < int32_t > ( context.seed ) >> 20 );
		}

		mask = all;
	}
	else {
		for ( int32_t j = 0; j < n; j++ ) {
			context.seed = celt_random ( context.seed );

			float noise = ( context.seed & 0x8000u ) ? 1.0f / 256.0f : -1.0f / 256.0f;

			x [ j ] = lowband [ j ] + noise;
		}

		mask = static_cast < uint32_t > ( fill );
	}

	celt_renormalise ( x, n, gain );

	return mask;
}

uint32_t media::celt_band ( celt_band_context& context, float* x, int32_t n, int32_t b, int32_t blocks, float* lowband, int32_t lm, float* lowband_out, float gain, float* scratch, int32_t fill ) {
	int32_t n0 = n;
	int32_t blocks0 = blocks;
	int32_t time_divide = 0;
	int32_t recombine = 0;
	bool long_blocks = blocks0 == 1;
	int32_t tf_change = context.tf_change;
	int32_t n_b = n / blocks;

	if ( n == 1 )
		return celt_band_single ( context, x, nullptr, lowband_out );

	if ( tf_change > 0 )
		recombine = tf_change;

	if ( scratch && lowband && ( recombine || ( ( n_b & 1 ) == 0 && tf_change < 0 ) || blocks0 > 1 ) ) {
		for ( int32_t j = 0; j < n; j++ )
			scratch [ j ] = lowband [ j ];

		lowband = scratch;
	}

	for ( int32_t k = 0; k < recombine; k++ ) {
		if ( lowband )
			celt_haar ( lowband, n >> k, 1 << k );

		fill = celt_bit_interleave [ fill & 0xF ] | celt_bit_interleave [ fill >> 4 ] << 2;
	}

	blocks >>= recombine;
	n_b <<= recombine;

	while ( ( n_b & 1 ) == 0 && tf_change < 0 ) {
		if ( lowband )
			celt_haar ( lowband, n_b, blocks );

		fill |= fill << blocks;
		blocks <<= 1;
		n_b >>= 1;
		time_divide++;
		tf_change++;
	}

	blocks0 = blocks;

	int32_t n_b0 = n_b;

	if ( blocks0 > 1 && lowband )
		celt_deinterleave ( lowband, n_b >> recombine, blocks0 << recombine, long_blocks );

	uint32_t mask = celt_partition ( context, x, n, b, blocks, lowband, lm, gain, fill );

	if ( blocks0 > 1 )
		celt_interleave ( x, n_b >> recombine, blocks0 << recombine, long_blocks );

	n_b = n_b0;
	blocks = blocks0;

	for ( int32_t k = 0; k < time_divide; k++ ) {
		blocks >>= 1;
		n_b <<= 1;
		mask |= mask >> blocks;
		celt_haar ( x, n_b, blocks );
	}

	for ( int32_t k = 0; k < recombine; k++ ) {
		mask = celt_bit_deinterleave [ mask & 0xF ];
		celt_haar ( x, n0 >> k, 1 << k );
	}

	blocks <<= recombine;

	if ( lowband_out ) {
		float scale = base::root ( static_cast < float > ( n0 ) );

		for ( int32_t j = 0; j < n0; j++ )
			lowband_out [ j ] = scale * x [ j ];
	}

	return mask & ( ( 1u << blocks ) - 1u );
}

void media::celt_stereo_merge ( float* x, float* y, float mid, int32_t n ) {
	float cross = 0.0f;
	float side = 0.0f;

	for ( int32_t i = 0; i < n; i++ ) {
		cross += y [ i ] * x [ i ];
		side += y [ i ] * y [ i ];
	}

	cross = mid * cross;

	float left_energy = mid * mid + side - 2.0f * cross;
	float right_energy = mid * mid + side + 2.0f * cross;

	if ( right_energy < 6e-4f || left_energy < 6e-4f ) {
		for ( int32_t i = 0; i < n; i++ )
			y [ i ] = x [ i ];

		return;
	}

	float left_gain = 1.0f / base::root ( left_energy );
	float right_gain = 1.0f / base::root ( right_energy );

	for ( int32_t i = 0; i < n; i++ ) {
		float l = mid * x [ i ];
		float r = y [ i ];

		x [ i ] = left_gain * ( l - r );
		y [ i ] = right_gain * ( l + r );
	}
}

uint32_t media::celt_band_stereo ( celt_band_context& context, float* x, float* y, int32_t n, int32_t b, int32_t blocks, float* lowband, int32_t lm, float* lowband_out, float* scratch, int32_t fill ) {
	if ( n == 1 )
		return celt_band_single ( context, x, y, lowband_out );

	int32_t original_fill = fill;
	celt_split split;

	celt_theta ( context, split, n, b, blocks, blocks, lm, true, fill );

	float mid = ( 1.0f / 32768.0f ) * static_cast < float > ( split.mid );
	float side = ( 1.0f / 32768.0f ) * static_cast < float > ( split.side );
	uint32_t mask = 0;

	if ( n == 2 ) {
		int32_t mbits = b;
		int32_t sbits = 0;

		if ( split.theta != 0 && split.theta != 16384 )
			sbits = 1 << opus_bit_resolution;

		mbits -= sbits;

		bool flip = split.theta > 8192;

		context.remaining_bits -= split.spent + sbits;

		float* x2 = flip ? y : x;
		float* y2 = flip ? x : y;
		int32_t sign = 0;

		if ( sbits )
			sign = static_cast < int32_t > ( opus_range_bits ( *context.range, 1 ) );

		sign = 1 - 2 * sign;
		mask = celt_band ( context, x2, n, mbits, blocks, lowband, lm, lowband_out, 1.0f, scratch, original_fill );
		y2 [ 0 ] = static_cast < float > ( -sign ) * x2 [ 1 ];
		y2 [ 1 ] = static_cast < float > ( sign ) * x2 [ 0 ];
		x [ 0 ] = mid * x [ 0 ];
		x [ 1 ] = mid * x [ 1 ];
		y [ 0 ] = side * y [ 0 ];
		y [ 1 ] = side * y [ 1 ];

		float t = x [ 0 ];

		x [ 0 ] = t - y [ 0 ];
		y [ 0 ] = t + y [ 0 ];
		t = x [ 1 ];
		x [ 1 ] = t - y [ 1 ];
		y [ 1 ] = t + y [ 1 ];
	}
	else {
		int32_t mbits = base::most ( 0, base::least ( b, ( b - split.delta ) / 2 ) );
		int32_t sbits = b - mbits;

		context.remaining_bits -= split.spent;

		int32_t rebalance = context.remaining_bits;

		if ( mbits >= sbits ) {
			mask = celt_band ( context, x, n, mbits, blocks, lowband, lm, lowband_out, 1.0f, scratch, fill );
			rebalance = mbits - ( rebalance - context.remaining_bits );

			if ( rebalance > 3 << opus_bit_resolution && split.theta != 0 )
				sbits += rebalance - ( 3 << opus_bit_resolution );

			mask |= celt_band ( context, y, n, sbits, blocks, nullptr, lm, nullptr, side, nullptr, fill >> blocks );
		}
		else {
			mask = celt_band ( context, y, n, sbits, blocks, nullptr, lm, nullptr, side, nullptr, fill >> blocks );
			rebalance = sbits - ( rebalance - context.remaining_bits );

			if ( rebalance > 3 << opus_bit_resolution && split.theta != 16384 )
				mbits += rebalance - ( 3 << opus_bit_resolution );

			mask |= celt_band ( context, x, n, mbits, blocks, lowband, lm, lowband_out, 1.0f, scratch, fill );
		}
	}

	if ( n != 2 )
		celt_stereo_merge ( x, y, mid, n );

	if ( split.inverse )
		for ( int32_t j = 0; j < n; j++ )
			y [ j ] = -y [ j ];

	return mask;
}

void media::celt_hybrid_folding ( float* norm, float* norm2, int32_t start, int32_t m, bool dual_stereo ) {
	int32_t n1 = m * ( celt_bands [ start + 1 ] - celt_bands [ start ] );
	int32_t n2 = m * ( celt_bands [ start + 2 ] - celt_bands [ start + 1 ] );

	for ( int32_t j = 0; j < n2 - n1; j++ )
		norm [ n1 + j ] = norm [ 2 * n1 - n2 + j ];

	if ( dual_stereo )
		for ( int32_t j = 0; j < n2 - n1; j++ )
			norm2 [ n1 + j ] = norm2 [ 2 * n1 - n2 + j ];
}

void media::celt_all_bands ( opus_range& from, const celt_band_request& request, float* x, float* y, uint8_t* collapse, uint32_t& seed ) {
	int32_t m = 1 << request.lm;
	int32_t blocks = request.short_blocks ? m : 1;
	int32_t channels = y ? 2 : 1;
	int32_t norm_offset = m * celt_bands [ request.start ];
	int32_t norm_size = m * celt_bands [ celt_band_count - 1 ] - norm_offset;
	float norm_buffer [ 2 * 8 * 100 ] = { };
	float* norm = norm_buffer;
	float* norm2 = norm_buffer + norm_size;
	float* scratch = x + m * celt_bands [ celt_band_count - 1 ];
	int32_t lowband_offset = 0;
	bool update_lowband = true;
	int32_t balance = request.balance;
	int32_t dual_stereo = request.dual_stereo;
	celt_band_context context;

	context.range = &from;
	context.intensity = request.intensity;
	context.spread = request.spread;
	context.seed = seed;
	context.disable_inverse = request.disable_inverse;
	context.avoid_split_noise = blocks > 1;

	for ( int32_t i = request.start; i < request.end; i++ ) {
		context.band = i;

		bool last = i == request.end - 1;
		float* bx = x + m * celt_bands [ i ];
		float* by = y ? y + m * celt_bands [ i ] : nullptr;
		int32_t n = m * celt_bands [ i + 1 ] - m * celt_bands [ i ];
		int32_t tell = static_cast < int32_t > ( opus_range_tell_frac ( from ) );

		if ( i != request.start )
			balance -= tell;

		int32_t remaining = request.total_bits - tell - 1;
		int32_t b = 0;

		context.remaining_bits = remaining;

		if ( i <= request.coded_bands - 1 ) {
			int32_t current = balance / base::least ( 3, request.coded_bands - i );

			b = base::most ( 0, base::least ( 16383, base::least ( remaining + 1, request.pulses [ i ] + current ) ) );
		}

		if ( ( m * celt_bands [ i ] - n >= m * celt_bands [ request.start ] || i == request.start + 1 ) && ( update_lowband || lowband_offset == 0 ) )
			lowband_offset = i;

		if ( i == request.start + 1 )
			celt_hybrid_folding ( norm, norm2, request.start, m, dual_stereo != 0 );

		int32_t tf_change = request.tf [ i ];

		context.tf_change = tf_change;

		if ( last )
			scratch = nullptr;

		int32_t effective = -1;
		uint32_t x_mask = 0;
		uint32_t y_mask = 0;

		if ( lowband_offset != 0 && ( request.spread != celt_spread_aggressive || blocks > 1 || tf_change < 0 ) ) {
			effective = base::most ( 0, m * celt_bands [ lowband_offset ] - norm_offset - n );

			int32_t fold_start = lowband_offset;

			while ( m * celt_bands [ --fold_start ] > effective + norm_offset ) {
			}

			int32_t fold_end = lowband_offset - 1;

			while ( ++fold_end < i && m * celt_bands [ fold_end ] < effective + norm_offset + n ) {
			}

			int32_t fold = fold_start;

			do {
				x_mask |= collapse [ fold * channels ];
				y_mask |= collapse [ fold * channels + channels - 1 ];
			} while ( ++fold < fold_end );
		}
		else
			x_mask = y_mask = ( 1u << blocks ) - 1u;

		if ( dual_stereo && i == request.intensity ) {
			dual_stereo = 0;

			for ( int32_t j = 0; j < m * celt_bands [ i ] - norm_offset; j++ )
				norm [ j ] = 0.5f * ( norm [ j ] + norm2 [ j ] );
		}

		float* out1 = last ? nullptr : norm + m * celt_bands [ i ] - norm_offset;
		float* low1 = effective != -1 ? norm + effective : nullptr;

		if ( dual_stereo ) {
			float* out2 = last ? nullptr : norm2 + m * celt_bands [ i ] - norm_offset;
			float* low2 = effective != -1 ? norm2 + effective : nullptr;

			x_mask = celt_band ( context, bx, n, b / 2, blocks, low1, request.lm, out1, 1.0f, scratch, static_cast < int32_t > ( x_mask ) );
			y_mask = celt_band ( context, by, n, b / 2, blocks, low2, request.lm, out2, 1.0f, scratch, static_cast < int32_t > ( y_mask ) );
		}
		else {
			if ( by )
				x_mask = celt_band_stereo ( context, bx, by, n, b, blocks, low1, request.lm, out1, scratch, static_cast < int32_t > ( x_mask | y_mask ) );
			else
				x_mask = celt_band ( context, bx, n, b, blocks, low1, request.lm, out1, 1.0f, scratch, static_cast < int32_t > ( x_mask | y_mask ) );

			y_mask = x_mask;
		}

		collapse [ i * channels ] = static_cast < uint8_t > ( x_mask );
		collapse [ i * channels + channels - 1 ] = static_cast < uint8_t > ( y_mask );
		balance += request.pulses [ i ] + tell;
		update_lowband = b > ( n << opus_bit_resolution );
		context.avoid_split_noise = false;
	}

	seed = context.seed;
}

void media::celt_anti_collapse ( float* x, const uint8_t* collapse, int32_t lm, int32_t channels, int32_t size, int32_t start, int32_t end, const float* energy, const float* previous1, const float* previous2, const int32_t* pulses, uint32_t seed ) {
	for ( int32_t i = start; i < end; i++ ) {
		int32_t n0 = celt_bands [ i + 1 ] - celt_bands [ i ];
		int32_t depth = static_cast < int32_t > ( static_cast < uint32_t > ( 1 + pulses [ i ] ) / static_cast < uint32_t > ( n0 ) ) >> lm;
		float threshold = 0.5f * celt_exp2 ( -0.125f * static_cast < float > ( depth ) );
		float root = 1.0f / base::root ( static_cast < float > ( n0 << lm ) );

		for ( int32_t c = 0; c < channels; c++ ) {
			float p1 = previous1 [ c * celt_band_count + i ];
			float p2 = previous2 [ c * celt_band_count + i ];

			if ( channels == 1 ) {
				p1 = base::most ( p1, previous1 [ celt_band_count + i ] );
				p2 = base::most ( p2, previous2 [ celt_band_count + i ] );
			}

			float difference = energy [ c * celt_band_count + i ] - base::least ( p1, p2 );

			difference = base::most ( 0.0f, difference );

			float r = 2.0f * celt_exp2 ( -difference );

			if ( lm == 3 )
				r *= 1.41421356f;

			r = base::least ( threshold, r );
			r = r * root;

			float* band = x + c * size + ( celt_bands [ i ] << lm );
			bool renormalize = false;

			for ( int32_t k = 0; k < 1 << lm; k++ )
				if ( !( collapse [ i * channels + c ] & 1 << k ) ) {
					for ( int32_t j = 0; j < n0; j++ ) {
						seed = celt_random ( seed );
						band [ ( j << lm ) + k ] = ( seed & 0x8000u ) ? r : -r;
					}

					renormalize = true;
				}

			if ( renormalize )
				celt_renormalise ( band, n0 << lm, 1.0f );
		}
	}
}

void media::celt_denormalise ( const float* x, float* frequencies, const float* energy, int32_t start, int32_t end, int32_t m, bool silence ) {
	int32_t n = m * celt_short_size;
	int32_t bound = m * celt_bands [ end ];

	if ( silence ) {
		bound = 0;
		start = 0;
		end = 0;
	}

	float* f = frequencies;
	const float* at = x + m * celt_bands [ start ];

	for ( int32_t i = 0; i < m * celt_bands [ start ]; i++ )
		*f++ = 0.0f;

	for ( int32_t i = start; i < end; i++ ) {
		int32_t j = m * celt_bands [ i ];
		int32_t band_end = m * celt_bands [ i + 1 ];
		float level = energy [ i ] + celt_means [ i ];
		float gain = celt_exp2 ( base::least ( 32.0f, level ) );

		do {
			*f++ = *at++ * gain;
		} while ( ++j < band_end );
	}

	for ( int32_t i = bound; i < n; i++ )
		frequencies [ i ] = 0.0f;
}