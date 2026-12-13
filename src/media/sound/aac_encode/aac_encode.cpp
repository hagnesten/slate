#include "media/sound/aac_encode/aac_encode.h"
#include "media/sound/aac_tables/aac_tables.h"
#include "media/sound/aac/aac.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

void media::aac_put ( aac_writer& into, uint32_t value, int32_t count ) {
	for ( int32_t i = count - 1; i >= 0; i-- ) {
		into.pending = ( into.pending << 1 ) | ( ( value >> i ) & 1u );
		into.filled++;
		into.bits++;

		if ( into.filled == 8 ) {
			into.bytes.push ( static_cast < uint8_t > ( into.pending ) );
			into.pending = 0;
			into.filled = 0;
		}
	}
}

void media::aac_align ( aac_writer& into ) {
	while ( into.filled != 0 )
		aac_put ( into, 0, 1 );
}

int32_t media::aac_rate_index ( int32_t rate ) {
	int32_t best = 4;
	int32_t distance = 0x7FFFFFFF;

	for ( int32_t i = 0; i < 12; i++ ) {
		int32_t gap = aac_rates [ i ] > rate ? aac_rates [ i ] - rate : rate - aac_rates [ i ];

		if ( gap < distance ) {
			distance = gap;
			best = i;
		}
	}

	return best;
}

void media::aac_encoder_start ( aac_encoder& into, int32_t rate, int32_t channels, int32_t bitrate ) {
	into.rate = rate;
	into.rate_index = aac_rate_index ( rate );
	into.channels = channels < 1 ? 1 : channels > 2 ? 2 : channels;
	into.bitrate = bitrate > 0 ? bitrate : 64000 * into.channels;
	into.target = static_cast < int32_t > ( static_cast < int64_t > ( into.bitrate ) * aac_frame_lines / ( rate > 0 ? rate : 44100 ) );
	into.reservoir = 0;
	into.arrived = 0;
	into.last_sequence = aac_only_long;
	into.noise_db = -10.0;
	aac_bank_prepare ( into.bank );
	into.powers.resize ( aac_largest_value + 1 );

	for ( int32_t i = 0; i <= aac_largest_value; i++ )
		into.powers [ i ] = static_cast < float > ( base::power_wide ( static_cast < double > ( i ), 4.0 / 3.0 ) );

	for ( int32_t c = 0; c < 2; c++ )
		for ( int32_t i = 0; i < 3 * aac_frame_lines; i++ )
			into.chunks [ c ] [ i ] = 0.0f;
}

void media::aac_specific_config ( const aac_encoder& from, uint8_t* out ) {
	out [ 0 ] = static_cast < uint8_t > ( 2 << 3 | from.rate_index >> 1 );
	out [ 1 ] = static_cast < uint8_t > ( ( from.rate_index & 1 ) << 7 | from.channels << 3 );
}

bool media::aac_attack ( const float* window ) {
	double energies [ 32 ] = { };

	for ( int32_t s = 0; s < 32; s++ ) {
		for ( int32_t i = 0; i < 64; i++ ) {
			double value = window [ s * 64 + i ];

			energies [ s ] += value * value;
		}
	}

	for ( int32_t s = 6; s < 25; s++ ) {
		double before = 0.0;

		for ( int32_t k = s - 4; k < s; k++ )
			before = energies [ k ] > before ? energies [ k ] : before;

		if ( energies [ s ] > 8.0 * before && energies [ s ] > 64.0e-6 )
			return true;
	}

	return false;
}

int32_t media::aac_next_sequence ( int32_t previous, bool attack_here, bool attack_next ) {
	if ( previous == aac_long_start )
		return aac_eight_short;

	if ( previous == aac_eight_short )
		return attack_here || attack_next ? aac_eight_short : aac_long_stop;

	return attack_next ? aac_long_start : aac_only_long;
}

void media::aac_analyze ( aac_encoder& into, int32_t channel, int32_t sequence ) {
	aac_bank& bank = into.bank;
	const float* samples = into.chunks [ channel ];
	float* spectrum = into.spectrum [ channel ];
	float scale = 2.0f * 32768.0f;

	if ( sequence == aac_eight_short ) {
		for ( int32_t w = 0; w < 8; w++ ) {
			for ( int32_t i = 0; i < aac_short_lines; i++ ) {
				bank.piece [ i ] = samples [ 448 + w * 128 + i ] * bank.sine_short [ i ];
				bank.piece [ 128 + i ] = samples [ 448 + w * 128 + 128 + i ] * bank.sine_short [ 127 - i ];
			}

			aac_forward ( bank.short_transform, bank.piece, spectrum + w * aac_short_lines, scale );
		}
	} else {
		for ( int32_t i = 0; i < aac_frame_lines; i++ ) {
			float left = sequence == aac_long_stop ? ( i < 448 ? 0.0f : i < 576 ? bank.sine_short [ i - 448 ] : 1.0f ) : bank.sine_long [ i ];
			float right = sequence == aac_long_start ? ( i < 448 ? 1.0f : i < 576 ? bank.sine_short [ 127 - ( i - 448 ) ] : 0.0f ) : bank.sine_long [ aac_frame_lines - 1 - i ];

			bank.block [ i ] = samples [ i ] * left;
			bank.block [ aac_frame_lines + i ] = samples [ aac_frame_lines + i ] * right;
		}

		aac_forward ( bank.long_transform, bank.block, spectrum, scale );
	}

	for ( int32_t i = 0; i < aac_frame_lines; i++ ) {
		float size = spectrum [ i ] < 0.0f ? -spectrum [ i ] : spectrum [ i ];

		into.magnitude [ channel ] [ i ] = static_cast < float > ( base::power_wide ( static_cast < double > ( size ), 0.75 ) );
	}
}

int32_t media::aac_band_offsets ( const aac_encoder& from, int32_t sequence, const uint16_t*& offsets ) {
	if ( sequence == aac_eight_short ) {
		offsets = aac_short_bands [ from.rate_index ];

		return aac_short_band_counts [ from.rate_index ];
	}

	offsets = aac_long_bands [ from.rate_index ];

	return aac_long_band_counts [ from.rate_index ];
}

float media::aac_band_error ( const aac_encoder& from, const float* values, const float* weights, int32_t count, int32_t scale ) {
	float shrink = static_cast < float > ( base::power_wide ( 2.0, -0.1875 * ( scale - 100 ) ) );
	float grow = static_cast < float > ( base::power_wide ( 2.0, 0.25 * ( scale - 100 ) ) );
	float error = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t q = static_cast < int32_t > ( weights [ i ] * shrink + 0.4054f );

		q = q > aac_largest_value ? aac_largest_value : q;

		float size = values [ i ] < 0.0f ? -values [ i ] : values [ i ];
		float gap = size - from.powers [ q ] * grow;

		error += gap * gap;
	}

	return error;
}

void media::aac_quantize_band ( const float* values, const float* weights, int32_t count, int32_t scale, int32_t* out ) {
	float shrink = static_cast < float > ( base::power_wide ( 2.0, -0.1875 * ( scale - 100 ) ) );

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t q = static_cast < int32_t > ( weights [ i ] * shrink + 0.4054f );

		q = q > aac_largest_value ? aac_largest_value : q;
		out [ i ] = values [ i ] < 0.0f ? -q : q;
	}
}

int32_t media::aac_book_cost ( int32_t book, const int32_t* values, int32_t count ) {
	int32_t dimension = aac_book_dimensions [ book ];
	bool sign = aac_book_signed [ book ];
	int32_t largest = aac_book_largest [ book ];
	const uint8_t* lengths = aac_book_bits [ book ];
	int32_t bits = 0;

	for ( int32_t k = 0; k < count; k += dimension ) {
		int32_t index = 0;

		for ( int32_t j = 0; j < dimension; j++ ) {
			int32_t value = values [ k + j ];
			int32_t size = value < 0 ? -value : value;

			if ( sign ) {
				if ( size > largest )
					return -1;

				index = index * ( dimension == 4 ? 3 : 2 * largest + 1 ) + value + largest;
			} else {
				if ( size > largest && book != 11 )
					return -1;

				int32_t coded = size > 16 && book == 11 ? 16 : size;

				index = index * ( dimension == 4 ? 3 : largest + 1 ) + coded;
				bits += size ? 1 : 0;

				if ( book == 11 && size >= 16 ) {
					int32_t ones = 0;

					while ( ( 1 << ( ones + 5 ) ) <= size )
						ones++;

					bits += 2 * ones + 5;
				}
			}
		}

		bits += lengths [ index ];
	}

	return bits;
}

int32_t media::aac_best_book ( const int32_t* values, int32_t count, int32_t& cost ) {
	int32_t largest = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t size = values [ i ] < 0 ? -values [ i ] : values [ i ];

		largest = size > largest ? size : largest;
	}

	cost = 0;

	if ( largest == 0 )
		return 0;

	int32_t best = 11;

	cost = 0x7FFFFFFF;

	for ( int32_t book = 1; book <= 11; book++ ) {
		if ( aac_book_largest [ book ] < largest && book != 11 )
			continue;

		int32_t bits = aac_book_cost ( book, values, count );

		if ( bits >= 0 && bits < cost ) {
			cost = bits;
			best = book;
		}
	}

	return best;
}

void media::aac_plan_channel ( aac_encoder& into, int32_t channel, int32_t sequence, double noise_db ) {
	aac_plan& plan = into.plans [ channel ];
	const uint16_t* offsets = nullptr;
	int32_t bands = aac_band_offsets ( into, sequence, offsets );
	bool shorts = sequence == aac_eight_short;
	float ratio = static_cast < float > ( base::power_wide ( 10.0, noise_db / 10.0 ) );
	float floor_energy = shorts ? 64.0f : 512.0f;
	int32_t cutoff = into.rate / 2;
	int32_t per_channel = into.bitrate / into.channels;
	int32_t lowpass = 5000 + per_channel / 5;
	int32_t lines = shorts ? aac_short_lines : aac_frame_lines;

	if ( lowpass < cutoff )
		cutoff = lowpass;

	plan.sequence = sequence;
	plan.windows = shorts ? 8 : 1;
	plan.max_sfb = 0;

	for ( int32_t i = 0; i < aac_frame_lines; i++ )
		plan.quantized [ i ] = 0;

	for ( int32_t w = 0; w < plan.windows; w++ ) {
		int32_t last = -1;
		float density [ 64 ] = { };
		float masked [ 64 ] = { };
		float bark [ 64 ] = { };

		for ( int32_t b = 0; b < bands; b++ ) {
			int32_t start = w * lines + offsets [ b ];
			int32_t count = offsets [ b + 1 ] - offsets [ b ];
			double middle = ( offsets [ b ] + offsets [ b + 1 ] ) * 0.5 * into.rate / ( 2.0 * lines );
			double squared = middle / 7500.0;
			float energy = 0.0f;

			for ( int32_t i = 0; i < count; i++ )
				energy += into.spectrum [ channel ] [ start + i ] * into.spectrum [ channel ] [ start + i ];

			density [ b ] = energy / count;
			bark [ b ] = static_cast < float > ( 13.0 * base::arc_tangent_wide ( 0.00076 * middle ) + 3.5 * base::arc_tangent_wide ( squared * squared ) );
		}

		float level = 0.0f;

		for ( int32_t b = 0; b < bands; b++ )
			level += density [ b ] * ( offsets [ b + 1 ] - offsets [ b ] );

		level /= lines;

		for ( int32_t b = 0; b < bands; b++ ) {
			for ( int32_t j = 0; j < bands; j++ ) {
				float distance = bark [ b ] - bark [ j ];
				float drop = distance >= 0.0f ? 15.0f * distance : -27.0f * distance;
				float spread = density [ j ] * static_cast < float > ( base::power_wide ( 10.0, -drop / 10.0 ) );

				masked [ b ] = spread > masked [ b ] ? spread : masked [ b ];
			}
		}

		for ( int32_t b = 0; b < bands; b++ ) {
			int32_t start = w * lines + offsets [ b ];
			int32_t count = offsets [ b + 1 ] - offsets [ b ];
			const float* values = into.spectrum [ channel ] + start;
			const float* weights = into.magnitude [ channel ] + start;
			float energy = density [ b ] * count;
			float peak = 0.0f;

			for ( int32_t i = 0; i < count; i++ )
				peak = weights [ i ] > peak ? weights [ i ] : peak;

			double logs = 0.0;

			for ( int32_t i = 0; i < count; i++ )
				logs += base::logarithm_wide ( static_cast < double > ( values [ i ] ) * values [ i ] + 1.0 );

			double flatness = density [ b ] > 0.0f ? base::exponent_wide ( logs / count ) / ( density [ b ] + 1.0 ) : 1.0;
			double deficit = flatness > 1.0e-30 ? -10.0 * base::logarithm_wide ( flatness ) / 2.302585092994046 : 60.0;
			double tonal = deficit / 25.0 > 1.0 ? 1.0 : deficit / 25.0;
			bool transparent = per_channel >= 128000;
			float allowed = transparent ? level * count * ratio : masked [ b ] * count * ratio * static_cast < float > ( base::power_wide ( 10.0, ( 1.0 - tonal ) * 2.8 ) );
			int32_t frequency = static_cast < int32_t > ( static_cast < int64_t > ( offsets [ b ] ) * into.rate / ( 2 * lines ) );

			allowed = allowed > floor_energy * count ? allowed : floor_energy * count;
			plan.books [ w ] [ b ] = 0;
			plan.scales [ w ] [ b ] = 0;

			if ( energy <= allowed || frequency >= cutoff )
				continue;

			if ( !shorts && per_channel < 96000 && tonal < 0.5 && frequency >= 4000 && count >= 4 ) {
				plan.books [ w ] [ b ] = aac_noise_book;
				plan.scales [ w ] [ b ] = static_cast < int32_t > ( 2.0 * base::logarithm_wide ( energy ) / 0.6931471805599453 + 0.5 );
				last = b;

				continue;
			}

			int32_t low = 0;

			while ( low < 255 && peak * static_cast < float > ( base::power_wide ( 2.0, -0.1875 * ( low - 100 ) ) ) + 0.4054f > aac_largest_value )
				low++;

			int32_t high = 255;

			if ( aac_band_error ( into, values, weights, count, low ) > allowed ) {
				high = low;
			} else {
				while ( low < high ) {
					int32_t middle = ( low + high + 1 ) / 2;

					if ( aac_band_error ( into, values, weights, count, middle ) <= allowed )
						low = middle;
					else
						high = middle - 1;
				}
			}

			int32_t scale = low;

			aac_quantize_band ( values, weights, count, scale, plan.quantized + start );

			bool any = false;

			for ( int32_t i = 0; i < count && !any; i++ )
				any = plan.quantized [ start + i ] != 0;

			if ( !any )
				continue;

			int32_t cost = 0;

			plan.books [ w ] [ b ] = aac_best_book ( plan.quantized + start, count, cost );
			plan.scales [ w ] [ b ] = scale;
			last = b;
		}

		plan.max_sfb = last + 1 > plan.max_sfb ? last + 1 : plan.max_sfb;
	}

	bool changed = true;

	while ( changed ) {
		changed = false;

		int32_t previous = -1;
		int32_t previous_w = 0;
		int32_t previous_b = 0;

		for ( int32_t w = 0; w < plan.windows; w++ ) {
			for ( int32_t b = 0; b < bands; b++ ) {
				int32_t book = plan.books [ w ] [ b ];

				if ( !book || book == aac_noise_book )
					continue;

				if ( previous >= 0 && plan.scales [ w ] [ b ] > previous + 60 ) {
					plan.scales [ w ] [ b ] = previous + 60;
					changed = true;
				}

				if ( previous >= 0 && previous > plan.scales [ w ] [ b ] + 60 ) {
					plan.scales [ previous_w ] [ previous_b ] = plan.scales [ w ] [ b ] + 60;
					changed = true;
				}

				previous = plan.scales [ w ] [ b ];
				previous_w = w;
				previous_b = b;
			}
		}
	}

	for ( int32_t w = 0; w < plan.windows; w++ ) {
		for ( int32_t b = 0; b < bands; b++ ) {
			int32_t book = plan.books [ w ] [ b ];

			if ( !book || book == aac_noise_book )
				continue;

			int32_t start = w * lines + offsets [ b ];
			int32_t count = offsets [ b + 1 ] - offsets [ b ];
			int32_t cost = 0;

			aac_quantize_band ( into.spectrum [ channel ] + start, into.magnitude [ channel ] + start, count, plan.scales [ w ] [ b ], plan.quantized + start );
			plan.books [ w ] [ b ] = aac_best_book ( plan.quantized + start, count, cost );
		}
	}

	plan.global_gain = 100;

	bool found = false;

	for ( int32_t w = 0; w < plan.windows && !found; w++ ) {
		for ( int32_t b = 0; b < bands && !found; b++ ) {
			if ( plan.books [ w ] [ b ] && plan.books [ w ] [ b ] != aac_noise_book ) {
				plan.global_gain = plan.scales [ w ] [ b ];
				found = true;
			}
		}
	}

	int32_t running = plan.global_gain;
	int32_t noise = plan.global_gain - 90;
	bool first_noise = true;

	for ( int32_t w = 0; w < plan.windows; w++ ) {
		for ( int32_t b = 0; b < bands; b++ ) {
			if ( plan.books [ w ] [ b ] == aac_noise_book ) {
				int32_t value = plan.scales [ w ] [ b ];
				int32_t reach = first_noise ? 255 : 60;
				int32_t floor_reach = first_noise ? 256 : 60;

				value = value > noise + reach ? noise + reach : value < noise - floor_reach ? noise - floor_reach : value;
				plan.scales [ w ] [ b ] = value;
				noise = value;
				first_noise = false;

				continue;
			}

			if ( !plan.books [ w ] [ b ] )
				continue;

			int32_t start = w * lines + offsets [ b ];
			int32_t count = offsets [ b + 1 ] - offsets [ b ];
			int32_t scale = plan.scales [ w ] [ b ];

			scale = scale > running + 60 ? running + 60 : scale < running - 60 ? running - 60 : scale;

			if ( scale != plan.scales [ w ] [ b ] ) {
				int32_t cost = 0;

				aac_quantize_band ( into.spectrum [ channel ] + start, into.magnitude [ channel ] + start, count, scale, plan.quantized + start );
				plan.scales [ w ] [ b ] = scale;
				plan.books [ w ] [ b ] = aac_best_book ( plan.quantized + start, count, cost );

				if ( !plan.books [ w ] [ b ] )
					continue;
			}

			running = scale;
		}
	}
}

int32_t media::aac_plan_bits ( const aac_plan& plan, const aac_encoder& from ) {
	const uint16_t* offsets = nullptr;
	int32_t width = plan.windows == 8 ? 3 : 5;
	int32_t escape = ( 1 << width ) - 1;
	int32_t lines = plan.windows == 8 ? aac_short_lines : aac_frame_lines;
	int32_t bits = 8 + 3;
	int32_t running = plan.global_gain;
	int32_t noise = plan.global_gain - 90;
	bool first_noise = true;

	aac_band_offsets ( from, plan.sequence, offsets );

	for ( int32_t w = 0; w < plan.windows; w++ ) {
		int32_t b = 0;

		while ( b < plan.max_sfb ) {
			int32_t book = plan.books [ w ] [ b ];
			int32_t length = 0;

			while ( b + length < plan.max_sfb && plan.books [ w ] [ b + length ] == book )
				length++;

			bits += 4 + width * ( length / escape + 1 );
			b += length;
		}

		for ( b = 0; b < plan.max_sfb; b++ ) {
			int32_t book = plan.books [ w ] [ b ];

			if ( !book )
				continue;

			if ( book == aac_noise_book ) {
				bits += first_noise ? 9 : aac_scale_bits [ plan.scales [ w ] [ b ] - noise + 60 ];
				noise = plan.scales [ w ] [ b ];
				first_noise = false;

				continue;
			}

			bits += aac_scale_bits [ plan.scales [ w ] [ b ] - running + 60 ];
			running = plan.scales [ w ] [ b ];
			bits += aac_book_cost ( book, plan.quantized + w * lines + offsets [ b ], offsets [ b + 1 ] - offsets [ b ] );
		}
	}

	return bits;
}

void media::aac_write_spectrum ( aac_writer& into, int32_t book, const int32_t* values, int32_t count ) {
	int32_t dimension = aac_book_dimensions [ book ];
	bool sign = aac_book_signed [ book ];
	int32_t largest = aac_book_largest [ book ];

	for ( int32_t k = 0; k < count; k += dimension ) {
		int32_t index = 0;

		for ( int32_t j = 0; j < dimension; j++ ) {
			int32_t value = values [ k + j ];
			int32_t size = value < 0 ? -value : value;

			if ( sign )
				index = index * ( dimension == 4 ? 3 : 2 * largest + 1 ) + value + largest;
			else
				index = index * ( dimension == 4 ? 3 : largest + 1 ) + ( size > 16 && book == 11 ? 16 : size );
		}

		aac_put ( into, aac_book_codes [ book ] [ index ], aac_book_bits [ book ] [ index ] );

		if ( sign )
			continue;

		for ( int32_t j = 0; j < dimension; j++ )
			if ( values [ k + j ] )
				aac_put ( into, values [ k + j ] < 0 ? 1u : 0u, 1 );

		if ( book != 11 )
			continue;

		for ( int32_t j = 0; j < 2; j++ ) {
			int32_t size = values [ k + j ] < 0 ? -values [ k + j ] : values [ k + j ];

			if ( size < 16 )
				continue;

			int32_t ones = 0;

			while ( ( 1 << ( ones + 5 ) ) <= size )
				ones++;

			for ( int32_t i = 0; i < ones; i++ )
				aac_put ( into, 1, 1 );

			aac_put ( into, 0, 1 );
			aac_put ( into, static_cast < uint32_t > ( size - ( 1 << ( ones + 4 ) ) ), ones + 4 );
		}
	}
}

void media::aac_write_info ( aac_writer& into, const aac_plan& plan, int32_t max_sfb ) {
	aac_put ( into, 0, 1 );
	aac_put ( into, static_cast < uint32_t > ( plan.sequence ), 2 );
	aac_put ( into, 0, 1 );

	if ( plan.windows == 8 ) {
		aac_put ( into, static_cast < uint32_t > ( max_sfb ), 4 );
		aac_put ( into, 0, 7 );
	} else {
		aac_put ( into, static_cast < uint32_t > ( max_sfb ), 6 );
		aac_put ( into, 0, 1 );
	}
}

void media::aac_write_stream ( aac_writer& into, const aac_plan& plan, const aac_encoder& from, bool info ) {
	const uint16_t* offsets = nullptr;
	int32_t width = plan.windows == 8 ? 3 : 5;
	int32_t escape = ( 1 << width ) - 1;
	int32_t lines = plan.windows == 8 ? aac_short_lines : aac_frame_lines;
	int32_t running = plan.global_gain;

	aac_band_offsets ( from, plan.sequence, offsets );
	aac_put ( into, static_cast < uint32_t > ( plan.global_gain ), 8 );

	if ( info )
		aac_write_info ( into, plan, plan.max_sfb );

	for ( int32_t w = 0; w < plan.windows; w++ ) {
		int32_t b = 0;

		while ( b < plan.max_sfb ) {
			int32_t book = plan.books [ w ] [ b ];
			int32_t length = 0;

			while ( b + length < plan.max_sfb && plan.books [ w ] [ b + length ] == book )
				length++;

			aac_put ( into, static_cast < uint32_t > ( book ), 4 );

			int32_t left = length;

			while ( left >= escape ) {
				aac_put ( into, static_cast < uint32_t > ( escape ), width );
				left -= escape;
			}

			aac_put ( into, static_cast < uint32_t > ( left ), width );
			b += length;
		}
	}

	int32_t noise = plan.global_gain - 90;
	bool first_noise = true;

	for ( int32_t w = 0; w < plan.windows; w++ ) {
		for ( int32_t b = 0; b < plan.max_sfb; b++ ) {
			if ( !plan.books [ w ] [ b ] )
				continue;

			if ( plan.books [ w ] [ b ] == aac_noise_book ) {
				int32_t step = plan.scales [ w ] [ b ] - noise;

				if ( first_noise )
					aac_put ( into, static_cast < uint32_t > ( step + 256 ), 9 );
				else
					aac_put ( into, aac_scale_codes [ step + 60 ], aac_scale_bits [ step + 60 ] );

				noise = plan.scales [ w ] [ b ];
				first_noise = false;

				continue;
			}

			int32_t delta = plan.scales [ w ] [ b ] - running + 60;

			aac_put ( into, aac_scale_codes [ delta ], aac_scale_bits [ delta ] );
			running = plan.scales [ w ] [ b ];
		}
	}

	aac_put ( into, 0, 3 );

	for ( int32_t w = 0; w < plan.windows; w++ )
		for ( int32_t b = 0; b < plan.max_sfb; b++ )
			if ( plan.books [ w ] [ b ] && plan.books [ w ] [ b ] != aac_noise_book )
				aac_write_spectrum ( into, plan.books [ w ] [ b ], plan.quantized + w * lines + offsets [ b ], offsets [ b + 1 ] - offsets [ b ] );
}

void media::aac_encode_block ( aac_encoder& into, int32_t sequence, base::list < uint8_t >& packet ) {
	int32_t overhead = into.channels == 2 ? 3 + 4 + 1 + 2 + ( sequence == aac_eight_short ? 12 : 10 ) + 3 : 3 + 4 + ( sequence == aac_eight_short ? 12 : 10 ) + 3;
	int64_t room = 6144 * into.channels - into.target;
	int64_t saving = into.target / 5 < room / 8 ? into.target / 5 : room / 8;
	int64_t budget = sequence == aac_eight_short ? into.target + into.reservoir / 2 : into.target - saving + into.reservoir / 16;
	int64_t ceiling = 6144 * into.channels - 64;
	double low = -60.0;
	double high = 30.0;

	budget = budget > ceiling ? ceiling : budget;

	for ( int32_t c = 0; c < into.channels; c++ )
		aac_analyze ( into, c, sequence );

	for ( int32_t step = 0; step < 9; step++ ) {
		double middle = step == 8 ? high : ( low + high ) / 2.0;
		int64_t bits = overhead;

		for ( int32_t c = 0; c < into.channels; c++ ) {
			aac_plan_channel ( into, c, sequence, middle );
			bits += aac_plan_bits ( into.plans [ c ], into );
		}

		if ( step == 8 )
			break;

		if ( bits <= budget )
			high = middle;
		else
			low = middle;
	}

	aac_writer writer;
	int32_t max_sfb = into.plans [ 0 ].max_sfb;

	if ( into.channels == 2 ) {
		max_sfb = into.plans [ 1 ].max_sfb > max_sfb ? into.plans [ 1 ].max_sfb : max_sfb;
		into.plans [ 0 ].max_sfb = max_sfb;
		into.plans [ 1 ].max_sfb = max_sfb;
		aac_put ( writer, 1, 3 );
		aac_put ( writer, 0, 4 );
		aac_put ( writer, 1, 1 );
		aac_write_info ( writer, into.plans [ 0 ], max_sfb );
		aac_put ( writer, 0, 2 );
		aac_write_stream ( writer, into.plans [ 0 ], into, false );
		aac_write_stream ( writer, into.plans [ 1 ], into, false );
	} else {
		aac_put ( writer, 0, 3 );
		aac_put ( writer, 0, 4 );
		aac_write_stream ( writer, into.plans [ 0 ], into, true );
	}

	aac_put ( writer, 7, 3 );
	aac_align ( writer );
	into.reservoir += into.target - static_cast < int64_t > ( writer.bytes.count ( ) ) * 8;
	into.reservoir = into.reservoir < 0 ? 0 : into.reservoir > room ? room : into.reservoir;
	packet = static_cast < base::list < uint8_t >&& > ( writer.bytes );
}

bool media::aac_encode_chunk ( aac_encoder& into, const float* interleaved, base::list < uint8_t >& packet ) {
	for ( int32_t c = 0; c < into.channels; c++ ) {
		float* chunk = into.chunks [ c ];

		for ( int32_t i = 0; i < 2 * aac_frame_lines; i++ )
			chunk [ i ] = chunk [ i + aac_frame_lines ];

		for ( int32_t i = 0; i < aac_frame_lines; i++ )
			chunk [ 2 * aac_frame_lines + i ] = interleaved [ i * into.channels + c ];
	}

	bool attack = false;

	for ( int32_t c = 0; c < into.channels; c++ )
		attack = attack || aac_attack ( into.chunks [ c ] + aac_frame_lines );

	into.attacks [ 0 ] = into.attacks [ 1 ];
	into.attacks [ 1 ] = attack;
	into.arrived++;

	if ( into.arrived < 2 )
		return false;

	int32_t sequence = aac_next_sequence ( into.last_sequence, into.attacks [ 0 ], into.attacks [ 1 ] );

	aac_encode_block ( into, sequence, packet );
	into.last_sequence = sequence;

	return true;
}

void media::aac_encode_push ( aac_encoder& into, const float* interleaved, int32_t frames, base::list < base::list < uint8_t > >& packets ) {
	for ( int32_t i = 0; i < frames * into.channels; i++ )
		into.queue.push ( interleaved [ i ] );

	int32_t whole = into.queue.count ( ) / ( aac_frame_lines * into.channels );

	for ( int32_t n = 0; n < whole; n++ ) {
		base::list < uint8_t > packet;

		if ( aac_encode_chunk ( into, into.queue.data ( ) + n * aac_frame_lines * into.channels, packet ) )
			packets.push ( packet );
	}

	int32_t used = whole * aac_frame_lines * into.channels;
	int32_t left = into.queue.count ( ) - used;

	for ( int32_t i = 0; i < left; i++ )
		into.queue [ i ] = into.queue [ used + i ];

	into.queue.resize ( left );
}

void media::aac_encode_finish ( aac_encoder& into, base::list < base::list < uint8_t > >& packets ) {
	base::list < float > silence;
	int32_t pad = aac_frame_lines * into.channels - into.queue.count ( );

	silence.resize ( aac_frame_lines * into.channels );

	if ( !into.queue.empty ( ) )
		aac_encode_push ( into, silence.data ( ), pad / into.channels, packets );

	for ( int32_t i = 0; i < 2; i++ )
		aac_encode_push ( into, silence.data ( ), aac_frame_lines, packets );
}