#include "media/sound/aac/aac.h"
#include "media/sound/aac_tables/aac_tables.h"
#include "media/sound/aac_sbr/aac_sbr.h"
#include "media/sound/aac_sbr_read/aac_sbr_read.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

uint32_t media::aac_take ( aac_bits& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		int64_t byte = from.at >> 3;
		uint32_t bit = byte < from.size ? ( from.data [ byte ] >> ( 7 - ( from.at & 7 ) ) ) & 1u : 0u;

		value = ( value << 1 ) | bit;
		from.at++;
	}

	return value;
}

void media::aac_tree_build ( base::list < int32_t >& nodes, const uint16_t* codes, const uint32_t* wide_codes, const uint8_t* lengths, int32_t count ) {
	nodes.clear ( );
	nodes.push ( 0 );
	nodes.push ( 0 );

	for ( int32_t c = 0; c < count; c++ ) {
		uint32_t code = codes ? codes [ c ] : wide_codes [ c ];
		int32_t length = lengths [ c ];
		int32_t node = 0;

		for ( int32_t b = length - 1; b >= 0; b-- ) {
			int32_t slot = node * 2 + static_cast < int32_t > ( ( code >> b ) & 1u );

			if ( b == 0 ) {
				nodes [ slot ] = -1 - c;
			} else {
				if ( nodes [ slot ] <= 0 ) {
					nodes [ slot ] = nodes.count ( ) / 2;
					nodes.push ( 0 );
					nodes.push ( 0 );
				}

				node = nodes [ slot ];
			}
		}
	}
}

int32_t media::aac_codeword ( const base::list < int32_t >& nodes, aac_bits& from ) {
	int32_t node = 0;

	for ( int32_t step = 0; step < 24 && from.at < from.size * 8; step++ ) {
		int32_t next = nodes [ node * 2 + static_cast < int32_t > ( aac_take ( from, 1 ) ) ];

		if ( next < 0 )
			return -1 - next;

		if ( next == 0 )
			return -1;

		node = next;
	}

	return -1;
}

void media::aac_prepare ( aac_decoder& decoder ) {
	for ( int32_t book = 1; book < 12; book++ )
		aac_tree_build ( decoder.trees [ book ], aac_book_codes [ book ], nullptr, aac_book_bits [ book ], aac_book_sizes [ book ] );

	aac_tree_build ( decoder.scale_tree, nullptr, aac_scale_codes, aac_scale_bits, 121 );
	decoder.powers.resize ( aac_largest_value + 1 );

	for ( int32_t i = 0; i <= aac_largest_value; i++ )
		decoder.powers [ i ] = static_cast < float > ( base::power_wide ( static_cast < double > ( i ), 4.0 / 3.0 ) );

	aac_bank_prepare ( decoder.bank );
}

bool media::aac_config_read ( const uint8_t* data, int64_t size, aac_config& out ) {
	aac_bits from;

	from.data = data;
	from.size = size;

	if ( size < 2 )
		return false;

	int32_t object = static_cast < int32_t > ( aac_take ( from, 5 ) );

	if ( object == 31 )
		object = 32 + static_cast < int32_t > ( aac_take ( from, 6 ) );

	int32_t index = static_cast < int32_t > ( aac_take ( from, 4 ) );
	int32_t rate = 0;

	if ( index == 15 )
		rate = static_cast < int32_t > ( aac_take ( from, 24 ) );
	else if ( index < 13 )
		rate = aac_rates [ index ];
	else
		return false;

	int32_t channels = static_cast < int32_t > ( aac_take ( from, 4 ) );

	if ( object == 5 || object == 29 ) {
		out.sbr = 1;
		out.ps = object == 29 ? 1 : 0;

		int32_t extended = static_cast < int32_t > ( aac_take ( from, 4 ) );

		out.extended_rate = extended == 15 ? static_cast < int32_t > ( aac_take ( from, 24 ) ) : extended < 13 ? aac_rates [ extended ] : 0;
		object = static_cast < int32_t > ( aac_take ( from, 5 ) );
	}

	if ( object != 2 || aac_take ( from, 1 ) )
		return false;

	if ( index == 15 ) {
		index = 0;

		while ( index < 12 && aac_rates [ index ] > rate )
			index++;
	}

	out.object = object;
	out.rate_index = index;
	out.rate = rate;
	out.channels = channels;

	return channels >= 1 && channels <= 7;
}

bool media::aac_adts_read ( const uint8_t* data, int64_t size, aac_config& out, int32_t& head, int32_t& length, int32_t& blocks ) {
	if ( size < 7 || data [ 0 ] != 0xFF || ( data [ 1 ] & 0xF6 ) != 0xF0 )
		return false;

	int32_t object = ( data [ 2 ] >> 6 ) + 1;
	int32_t index = ( data [ 2 ] >> 2 ) & 15;
	int32_t channels = ( ( data [ 2 ] & 1 ) << 2 ) | ( data [ 3 ] >> 6 );

	length = ( ( data [ 3 ] & 3 ) << 11 ) | ( data [ 4 ] << 3 ) | ( data [ 5 ] >> 5 );
	blocks = ( data [ 6 ] & 3 ) + 1;
	head = ( data [ 1 ] & 1 ) ? 7 : 9;

	if ( object != 2 || index > 12 || channels < 1 || channels > 7 || length < head )
		return false;

	out.object = object;
	out.rate_index = index;
	out.rate = aac_rates [ index ];
	out.channels = channels;

	return true;
}

bool media::aac_info_read ( aac_bits& from, const aac_config& config, aac_info& info ) {
	aac_take ( from, 1 );
	info.sequence = static_cast < int32_t > ( aac_take ( from, 2 ) );
	info.shape = static_cast < int32_t > ( aac_take ( from, 1 ) );
	info.groups = 1;
	info.group_lengths [ 0 ] = 1;

	if ( info.sequence == aac_eight_short ) {
		info.max_sfb = static_cast < int32_t > ( aac_take ( from, 4 ) );

		uint32_t grouping = aac_take ( from, 7 );

		info.windows = 8;

		for ( int32_t i = 0; i < 7; i++ ) {
			if ( grouping & ( 1u << ( 6 - i ) ) ) {
				info.group_lengths [ info.groups - 1 ]++;
			} else {
				info.group_lengths [ info.groups ] = 1;
				info.groups++;
			}
		}

		info.band_count = aac_short_band_counts [ config.rate_index ];
		info.offsets = aac_short_bands [ config.rate_index ];
	} else {
		info.max_sfb = static_cast < int32_t > ( aac_take ( from, 6 ) );
		info.windows = 1;
		info.band_count = aac_long_band_counts [ config.rate_index ];
		info.offsets = aac_long_bands [ config.rate_index ];

		if ( aac_take ( from, 1 ) )
			return false;
	}

	return info.max_sfb <= info.band_count;
}

bool media::aac_sections_read ( aac_bits& from, aac_stream& stream ) {
	const aac_info& info = stream.info;
	int32_t width = info.windows == 8 ? 3 : 5;
	uint32_t escape = ( 1u << width ) - 1u;

	for ( int32_t g = 0; g < info.groups; g++ ) {
		int32_t k = 0;

		while ( k < info.max_sfb ) {
			int32_t book = static_cast < int32_t > ( aac_take ( from, 4 ) );
			int32_t length = 0;
			uint32_t step = 0;

			if ( book == 12 )
				return false;

			do {
				step = aac_take ( from, width );
				length += static_cast < int32_t > ( step );

				if ( from.at > from.size * 8 )
					return false;
			} while ( step == escape );

			if ( k + length > info.max_sfb || length == 0 )
				return false;

			for ( int32_t sfb = k; sfb < k + length; sfb++ )
				stream.books [ g ] [ sfb ] = static_cast < uint8_t > ( book );

			k += length;
		}

		for ( int32_t sfb = info.max_sfb; sfb < 64; sfb++ )
			stream.books [ g ] [ sfb ] = 0;
	}

	return true;
}

bool media::aac_scales_read ( const aac_decoder& decoder, aac_bits& from, aac_stream& stream ) {
	int32_t scale = stream.global_gain;
	int32_t position = 0;
	int32_t noise = stream.global_gain - 90;
	bool first_noise = true;

	for ( int32_t g = 0; g < stream.info.groups; g++ ) {
		for ( int32_t sfb = 0; sfb < stream.info.max_sfb; sfb++ ) {
			int32_t book = stream.books [ g ] [ sfb ];

			if ( book == 0 ) {
				stream.scales [ g ] [ sfb ] = 0;

				continue;
			}

			if ( book == aac_flipped_book || book == aac_intensity_book ) {
				int32_t code = aac_codeword ( decoder.scale_tree, from );

				if ( code < 0 )
					return false;

				position += code - 60;
				stream.scales [ g ] [ sfb ] = position;
			} else if ( book == aac_noise_book ) {
				if ( first_noise ) {
					noise += static_cast < int32_t > ( aac_take ( from, 9 ) ) - 256;
					first_noise = false;
				} else {
					int32_t code = aac_codeword ( decoder.scale_tree, from );

					if ( code < 0 )
						return false;

					noise += code - 60;
				}

				stream.scales [ g ] [ sfb ] = noise;
			} else {
				int32_t code = aac_codeword ( decoder.scale_tree, from );

				if ( code < 0 )
					return false;

				scale += code - 60;

				if ( scale < 0 || scale > 255 )
					return false;

				stream.scales [ g ] [ sfb ] = scale;
			}
		}
	}

	return true;
}

bool media::aac_tns_read ( aac_bits& from, aac_stream& stream ) {
	bool shorts = stream.info.windows == 8;
	double half_pi = 1.5707963267948966;

	for ( int32_t w = 0; w < stream.info.windows; w++ ) {
		int32_t filters = static_cast < int32_t > ( aac_take ( from, shorts ? 1 : 2 ) );
		int32_t resolution = 3;

		stream.tns.filters [ w ] = filters;

		if ( filters )
			resolution += static_cast < int32_t > ( aac_take ( from, 1 ) );

		double positive = ( static_cast < double > ( 1 << ( resolution - 1 ) ) - 0.5 ) / half_pi;
		double negative = ( static_cast < double > ( 1 << ( resolution - 1 ) ) + 0.5 ) / half_pi;

		for ( int32_t f = 0; f < filters; f++ ) {
			int32_t order = 0;

			stream.tns.lengths [ w ] [ f ] = static_cast < int32_t > ( aac_take ( from, shorts ? 4 : 6 ) );
			order = static_cast < int32_t > ( aac_take ( from, shorts ? 3 : 5 ) );

			if ( order > ( shorts ? 7 : 12 ) )
				return false;

			stream.tns.orders [ w ] [ f ] = order;

			if ( !order )
				continue;

			stream.tns.down [ w ] [ f ] = aac_take ( from, 1 ) != 0;

			int32_t bits = resolution - static_cast < int32_t > ( aac_take ( from, 1 ) );

			for ( int32_t i = 0; i < order; i++ ) {
				int32_t value = static_cast < int32_t > ( aac_take ( from, bits ) );

				if ( value & ( 1 << ( bits - 1 ) ) )
					value -= 1 << bits;

				double scaled = static_cast < double > ( value ) / ( value >= 0 ? positive : negative );

				stream.tns.coefs [ w ] [ f ] [ i ] = static_cast < float > ( base::sine_wide ( scaled ) );
			}
		}
	}

	return true;
}

bool media::aac_spectrum_read ( const aac_decoder& decoder, aac_bits& from, aac_stream& stream ) {
	const aac_info& info = stream.info;
	int32_t window = 0;

	for ( int32_t i = 0; i < aac_frame_lines; i++ )
		stream.quantized [ i ] = 0;

	for ( int32_t g = 0; g < info.groups; g++ ) {
		for ( int32_t sfb = 0; sfb < info.max_sfb; sfb++ ) {
			int32_t book = stream.books [ g ] [ sfb ];

			if ( book == 0 || book >= aac_noise_book )
				continue;

			int32_t dimension = aac_book_dimensions [ book ];
			bool sign = aac_book_signed [ book ];
			int32_t largest = aac_book_largest [ book ];

			for ( int32_t w = window; w < window + info.group_lengths [ g ]; w++ ) {
				for ( int32_t k = info.offsets [ sfb ]; k < info.offsets [ sfb + 1 ]; k += dimension ) {
					int32_t index = aac_codeword ( decoder.trees [ book ], from );
					int32_t values [ 4 ] = { };

					if ( index < 0 )
						return false;

					if ( dimension == 4 ) {
						values [ 0 ] = index / 27;
						values [ 1 ] = ( index / 9 ) % 3;
						values [ 2 ] = ( index / 3 ) % 3;
						values [ 3 ] = index % 3;

						if ( sign )
							for ( int32_t j = 0; j < 4; j++ )
								values [ j ] -= 1;
					} else {
						int32_t modulo = sign ? 2 * largest + 1 : largest + 1;

						values [ 0 ] = index / modulo;
						values [ 1 ] = index % modulo;

						if ( sign ) {
							values [ 0 ] -= largest;
							values [ 1 ] -= largest;
						}
					}

					if ( !sign )
						for ( int32_t j = 0; j < dimension; j++ )
							if ( values [ j ] && aac_take ( from, 1 ) )
								values [ j ] = -values [ j ];

					if ( book == 11 ) {
						for ( int32_t j = 0; j < 2; j++ ) {
							int32_t size = values [ j ] < 0 ? -values [ j ] : values [ j ];

							if ( size != 16 )
								continue;

							int32_t ones = 0;

							while ( aac_take ( from, 1 ) ) {
								ones++;

								if ( ones > 8 )
									return false;
							}

							size = ( 1 << ( ones + 4 ) ) + static_cast < int32_t > ( aac_take ( from, ones + 4 ) );
							values [ j ] = values [ j ] < 0 ? -size : size;
						}
					}

					for ( int32_t j = 0; j < dimension; j++ )
						stream.quantized [ w * aac_short_lines * ( info.windows == 8 ? 1 : 0 ) + k + j ] = values [ j ];
				}
			}
		}

		window += info.group_lengths [ g ];
	}

	return from.at <= from.size * 8;
}

bool media::aac_stream_read ( const aac_decoder& decoder, aac_bits& from, aac_stream& stream, bool common ) {
	stream.global_gain = static_cast < int32_t > ( aac_take ( from, 8 ) );

	if ( !common && !aac_info_read ( from, decoder.config, stream.info ) )
		return false;

	if ( !aac_sections_read ( from, stream ) || !aac_scales_read ( decoder, from, stream ) )
		return false;

	stream.pulse = aac_take ( from, 1 ) != 0;

	if ( stream.pulse ) {
		if ( stream.info.windows == 8 )
			return false;

		stream.pulse_count = static_cast < int32_t > ( aac_take ( from, 2 ) ) + 1;
		stream.pulse_start = static_cast < int32_t > ( aac_take ( from, 6 ) );

		for ( int32_t i = 0; i < stream.pulse_count; i++ ) {
			stream.pulse_offsets [ i ] = static_cast < int32_t > ( aac_take ( from, 5 ) );
			stream.pulse_amps [ i ] = static_cast < int32_t > ( aac_take ( from, 4 ) );
		}

		if ( stream.pulse_start >= stream.info.band_count )
			return false;
	}

	stream.tns_on = aac_take ( from, 1 ) != 0;

	if ( stream.tns_on && !aac_tns_read ( from, stream ) )
		return false;

	if ( aac_take ( from, 1 ) )
		return false;

	return aac_spectrum_read ( decoder, from, stream );
}

void media::aac_dequantize ( aac_decoder& decoder, aac_stream& stream ) {
	const aac_info& info = stream.info;
	int32_t stride = info.windows == 8 ? aac_short_lines : 0;
	int32_t window = 0;
	double ln2 = 0.6931471805599453;

	if ( stream.pulse ) {
		int32_t k = info.offsets [ stream.pulse_start ];

		for ( int32_t i = 0; i < stream.pulse_count; i++ ) {
			k += stream.pulse_offsets [ i ];

			if ( k >= aac_frame_lines )
				break;

			stream.quantized [ k ] += stream.quantized [ k ] > 0 ? stream.pulse_amps [ i ] : -stream.pulse_amps [ i ];
		}
	}

	for ( int32_t i = 0; i < aac_frame_lines; i++ )
		stream.spectrum [ i ] = 0.0f;

	for ( int32_t g = 0; g < info.groups; g++ ) {
		for ( int32_t sfb = 0; sfb < info.max_sfb; sfb++ ) {
			int32_t book = stream.books [ g ] [ sfb ];
			int32_t start = info.offsets [ sfb ];
			int32_t end = info.offsets [ sfb + 1 ];

			if ( book == 0 || book == aac_flipped_book || book == aac_intensity_book )
				continue;

			if ( book == aac_noise_book ) {
				float level = static_cast < float > ( base::exponent_wide ( 0.25 * static_cast < double > ( stream.scales [ g ] [ sfb ] ) * ln2 ) );

				for ( int32_t w = window; w < window + info.group_lengths [ g ]; w++ ) {
					float* lines = stream.spectrum + w * stride + start;
					float energy = 0.0f;

					for ( int32_t k = 0; k < end - start; k++ ) {
						decoder.seed = decoder.seed * 1664525u + 1013904223u;
						lines [ k ] = static_cast < float > ( static_cast < int32_t > ( decoder.seed ) );
						energy += lines [ k ] * lines [ k ];
					}

					float scale = energy > 0.0f ? level / static_cast < float > ( base::power_wide ( static_cast < double > ( energy ), 0.5 ) ) : 0.0f;

					for ( int32_t k = 0; k < end - start; k++ )
						lines [ k ] *= scale;
				}

				continue;
			}

			float gain = static_cast < float > ( base::exponent_wide ( 0.25 * static_cast < double > ( stream.scales [ g ] [ sfb ] - 100 ) * ln2 ) );

			for ( int32_t w = window; w < window + info.group_lengths [ g ]; w++ ) {
				for ( int32_t k = start; k < end; k++ ) {
					int32_t value = stream.quantized [ w * stride + k ];
					int32_t size = base::least ( value < 0 ? -value : value, aac_largest_value );
					float magnitude = decoder.powers [ size ] * gain;

					stream.spectrum [ w * stride + k ] = value < 0 ? -magnitude : magnitude;
				}
			}
		}

		window += info.group_lengths [ g ];
	}
}

void media::aac_joint ( aac_decoder& decoder, int32_t mask ) {
	aac_stream& left = decoder.left;
	aac_stream& right = decoder.right;
	const aac_info& info = right.info;
	int32_t stride = info.windows == 8 ? aac_short_lines : 0;
	int32_t window = 0;
	double ln2 = 0.6931471805599453;

	for ( int32_t g = 0; g < info.groups; g++ ) {
		for ( int32_t sfb = 0; sfb < info.max_sfb; sfb++ ) {
			int32_t start = info.offsets [ sfb ];
			int32_t end = info.offsets [ sfb + 1 ];
			int32_t book = right.books [ g ] [ sfb ];
			bool used = mask && decoder.ms_used [ g ] [ sfb ];

			if ( book == aac_flipped_book || book == aac_intensity_book ) {
				double sign = book == aac_intensity_book ? 1.0 : -1.0;

				if ( used )
					sign = -sign;

				float scale = static_cast < float > ( sign * base::exponent_wide ( -0.25 * static_cast < double > ( right.scales [ g ] [ sfb ] ) * ln2 ) );

				for ( int32_t w = window; w < window + info.group_lengths [ g ]; w++ )
					for ( int32_t k = start; k < end; k++ )
						right.spectrum [ w * stride + k ] = left.spectrum [ w * stride + k ] * scale;

				continue;
			}

			if ( !used || left.books [ g ] [ sfb ] >= aac_noise_book || book >= aac_noise_book )
				continue;

			for ( int32_t w = window; w < window + info.group_lengths [ g ]; w++ ) {
				for ( int32_t k = start; k < end; k++ ) {
					float middle = left.spectrum [ w * stride + k ];
					float side = right.spectrum [ w * stride + k ];

					left.spectrum [ w * stride + k ] = middle + side;
					right.spectrum [ w * stride + k ] = middle - side;
				}
			}
		}

		window += info.group_lengths [ g ];
	}
}

void media::aac_tns_apply ( const aac_decoder& decoder, aac_stream& stream ) {
	if ( !stream.tns_on )
		return;

	const aac_info& info = stream.info;
	bool shorts = info.windows == 8;
	int32_t most = shorts ? aac_tns_short_bands [ decoder.config.rate_index ] : aac_tns_long_bands [ decoder.config.rate_index ];

	most = base::least ( most, info.max_sfb );

	for ( int32_t w = 0; w < info.windows; w++ ) {
		float* lines = stream.spectrum + ( shorts ? w * aac_short_lines : 0 );
		int32_t bottom = info.band_count;

		for ( int32_t f = 0; f < stream.tns.filters [ w ]; f++ ) {
			int32_t top = bottom;
			int32_t order = stream.tns.orders [ w ] [ f ];
			float lpc [ 33 ] = { };
			float held [ 33 ] = { };

			bottom = base::most ( top - stream.tns.lengths [ w ] [ f ], 0 );

			if ( !order )
				continue;

			lpc [ 0 ] = 1.0f;

			for ( int32_t m = 1; m <= order; m++ ) {
				float k = stream.tns.coefs [ w ] [ f ] [ m - 1 ];

				for ( int32_t i = 1; i < m; i++ )
					held [ i ] = lpc [ i ] + k * lpc [ m - i ];

				for ( int32_t i = 1; i < m; i++ )
					lpc [ i ] = held [ i ];

				lpc [ m ] = k;
			}

			int32_t start = info.offsets [ base::least ( bottom, most ) ];
			int32_t end = info.offsets [ base::least ( top, most ) ];
			int32_t size = end - start;

			if ( size <= 0 )
				continue;

			int32_t step = stream.tns.down [ w ] [ f ] ? -1 : 1;
			int32_t at = step < 0 ? end - 1 : start;

			for ( int32_t m = 0; m < size; m++, at += step ) {
				float value = lines [ at ];

				for ( int32_t i = 1; i <= base::least ( m, order ); i++ )
					value -= lines [ at - i * step ] * lpc [ i ];

				lines [ at ] = value;
			}
		}
	}
}

void media::aac_render ( aac_decoder& decoder, aac_stream& stream, int32_t channel ) {
	if ( channel >= aac_max_channels )
		return;

	aac_tns_apply ( decoder, stream );
	aac_bank_run ( decoder.bank, decoder.history [ channel ], stream.info.sequence, stream.info.shape, stream.spectrum, decoder.output [ channel ] );
	decoder.produced = base::most ( decoder.produced, channel + 1 );
}

bool media::aac_skip_program ( aac_bits& from ) {
	aac_take ( from, 4 + 2 + 4 );

	int32_t front = static_cast < int32_t > ( aac_take ( from, 4 ) );
	int32_t side = static_cast < int32_t > ( aac_take ( from, 4 ) );
	int32_t back = static_cast < int32_t > ( aac_take ( from, 4 ) );
	int32_t effects = static_cast < int32_t > ( aac_take ( from, 2 ) );
	int32_t data = static_cast < int32_t > ( aac_take ( from, 3 ) );
	int32_t coupled = static_cast < int32_t > ( aac_take ( from, 4 ) );

	for ( int32_t i = 0; i < 3; i++ )
		if ( aac_take ( from, 1 ) )
			aac_take ( from, i == 2 ? 3 : 4 );

	aac_take ( from, 5 * ( front + side + back ) + 4 * effects + 4 * data + 5 * coupled );
	from.at = ( from.at + 7 ) & ~static_cast < int64_t > ( 7 );

	int32_t comment = static_cast < int32_t > ( aac_take ( from, 8 ) );

	from.at += comment * 8;

	return from.at <= from.size * 8;
}

media::sbr_state& media::aac_sbr_for ( aac_decoder& decoder, int32_t index, int32_t element ) {
	while ( decoder.sbr_states.count ( ) <= index ) {
		sbr_state* state = new ( base::allocate ( sizeof ( sbr_state ) ) ) sbr_state ( );

		state->element = element;
		state->parametric = decoder.config.channels == 1 && element == 0 && index == 0;
		sbr_prepare ( *state );
		decoder.sbr_states.push ( state );
	}

	return *decoder.sbr_states [ index ];
}

void media::aac_release ( aac_decoder& decoder ) {
	for ( int32_t i = 0; i < decoder.sbr_states.count ( ); i++ ) {
		decoder.sbr_states [ i ]->~sbr_state ( );
		base::release ( decoder.sbr_states [ i ] );
	}

	decoder.sbr_states.clear ( );
}

void media::aac_extension ( aac_decoder& decoder, aac_bits& from, int32_t count ) {
	if ( count <= 0 )
		return;

	int32_t type = static_cast < int32_t > ( aac_take ( from, 4 ) );
	int32_t last = decoder.element_count - 1;

	if ( ( type == 13 || type == 14 ) && last >= 0 && decoder.sbr_mode != -1 ) {
		sbr_books_prepare ( decoder.books );

		if ( !decoder.transform.ready )
			sbr_transform_prepare ( decoder.transform );

		sbr_state& state = aac_sbr_for ( decoder, last, decoder.element_types [ last ] );

		sbr_decode_extension ( decoder.books, state, from, type == 14, count, decoder.element_types [ last ], decoder.config.rate );
		decoder.sbr_found = true;

		return;
	}

	from.at += static_cast < int64_t > ( count ) * 8 - 4;
}

void media::aac_finish_block ( aac_decoder& decoder ) {
	if ( decoder.sbr_mode == 0 )
		decoder.sbr_mode = decoder.sbr_found || decoder.config.sbr == 1 ? 1 : -1;

	if ( decoder.sbr_mode != 1 )
		return;

	if ( !decoder.transform.ready )
		sbr_transform_prepare ( decoder.transform );

	decoder.frame_lines = 2 * aac_frame_lines;

	for ( int32_t e = 0; e < decoder.element_count; e++ ) {
		int32_t type = decoder.element_types [ e ];
		int32_t channel = decoder.element_channels [ e ];

		if ( channel >= aac_max_channels )
			continue;

		sbr_state& state = aac_sbr_for ( decoder, e, type );
		bool second = ( type == 1 || state.parametric ) && channel + 1 < aac_max_channels;
		float* right = second ? decoder.output [ channel + 1 ] : nullptr;

		sbr_apply ( decoder.transform, state, type, decoder.output [ channel ], right );

		if ( state.parametric )
			decoder.produced = base::most ( decoder.produced, channel + 2 );
	}
}

bool media::aac_block ( aac_decoder& decoder, aac_bits& from ) {
	int32_t channel = 0;

	decoder.produced = 0;
	decoder.element_count = 0;

	for ( int32_t elements = 0; elements < 64; elements++ ) {
		if ( from.at + 3 > from.size * 8 )
			return false;

		int32_t kind = static_cast < int32_t > ( aac_take ( from, 3 ) );

		if ( kind == 7 ) {
			aac_finish_block ( decoder );

			return true;
		}

		if ( ( kind == 0 || kind == 1 || kind == 3 ) && decoder.element_count < 16 ) {
			decoder.element_types [ decoder.element_count ] = kind;
			decoder.element_channels [ decoder.element_count ] = channel;
			decoder.element_count++;
		}

		if ( kind == 0 || kind == 3 ) {
			aac_take ( from, 4 );

			if ( !aac_stream_read ( decoder, from, decoder.left, false ) )
				return false;

			aac_dequantize ( decoder, decoder.left );
			aac_render ( decoder, decoder.left, channel++ );
		} else if ( kind == 1 ) {
			aac_take ( from, 4 );

			bool common = aac_take ( from, 1 ) != 0;
			int32_t mask = 0;

			for ( int32_t g = 0; g < 8; g++ )
				for ( int32_t sfb = 0; sfb < 64; sfb++ )
					decoder.ms_used [ g ] [ sfb ] = false;

			if ( common ) {
				if ( !aac_info_read ( from, decoder.config, decoder.left.info ) )
					return false;

				decoder.right.info = decoder.left.info;
				mask = static_cast < int32_t > ( aac_take ( from, 2 ) );

				for ( int32_t g = 0; g < decoder.left.info.groups; g++ )
					for ( int32_t sfb = 0; sfb < decoder.left.info.max_sfb; sfb++ )
						decoder.ms_used [ g ] [ sfb ] = mask == 2 || ( mask == 1 && aac_take ( from, 1 ) );
			}

			if ( !aac_stream_read ( decoder, from, decoder.left, common ) || !aac_stream_read ( decoder, from, decoder.right, common ) )
				return false;

			aac_dequantize ( decoder, decoder.left );
			aac_dequantize ( decoder, decoder.right );

			if ( common )
				aac_joint ( decoder, mask );

			aac_render ( decoder, decoder.left, channel++ );
			aac_render ( decoder, decoder.right, channel++ );
		} else if ( kind == 4 ) {
			aac_take ( from, 4 );

			bool align = aac_take ( from, 1 ) != 0;
			int32_t count = static_cast < int32_t > ( aac_take ( from, 8 ) );

			if ( count == 255 )
				count += static_cast < int32_t > ( aac_take ( from, 8 ) );

			if ( align )
				from.at = ( from.at + 7 ) & ~static_cast < int64_t > ( 7 );

			from.at += count * 8;
		} else if ( kind == 5 ) {
			if ( !aac_skip_program ( from ) )
				return false;
		} else if ( kind == 6 ) {
			int32_t count = static_cast < int32_t > ( aac_take ( from, 4 ) );

			if ( count == 15 )
				count += static_cast < int32_t > ( aac_take ( from, 8 ) ) - 1;

			aac_extension ( decoder, from, count );
		} else {
			return false;
		}
	}

	return false;
}

void media::aac_mix ( const aac_decoder& decoder, int32_t channels, base::list < float >& samples ) {
	float half = 0.70710678118654752f;

	for ( int32_t i = 0; i < decoder.frame_lines; i++ ) {
		if ( channels == 1 ) {
			samples.push ( decoder.output [ 0 ] [ i ] );
		} else if ( decoder.produced <= 2 ) {
			samples.push ( decoder.output [ 0 ] [ i ] );
			samples.push ( decoder.output [ decoder.produced > 1 ? 1 : 0 ] [ i ] );
		} else {
			float center = decoder.output [ 0 ] [ i ] * half;
			float left = decoder.output [ 1 ] [ i ] + center;
			float right = decoder.output [ 2 ] [ i ] + center;

			for ( int32_t c = 3; c + 1 < decoder.produced && c < 5; c += 2 ) {
				left += decoder.output [ c ] [ i ] * half;
				right += decoder.output [ c + 1 ] [ i ] * half;
			}

			if ( decoder.produced == 4 ) {
				left += decoder.output [ 3 ] [ i ] * half;
				right += decoder.output [ 3 ] [ i ] * half;
			}

			samples.push ( left );
			samples.push ( right );
		}
	}
}

bool media::aac_is ( const uint8_t* data, int64_t size ) {
	aac_config config;
	int32_t head = 0;
	int32_t length = 0;
	int32_t blocks = 0;
	int32_t next_head = 0;
	int32_t next_length = 0;

	if ( !aac_adts_read ( data, size, config, head, length, blocks ) )
		return false;

	return length == size || aac_adts_read ( data + length, size - length, config, next_head, next_length, blocks );
}

bool media::aac_read ( const uint8_t* data, int64_t size, sound& out ) {
	aac_decoder decoder;
	int64_t at = 0;
	bool first = true;
	int32_t frames = 0;

	aac_prepare ( decoder );
	out.samples.clear ( );

	while ( at + 7 <= size ) {
		aac_config config;
		int32_t head = 0;
		int32_t length = 0;
		int32_t blocks = 0;

		if ( !aac_adts_read ( data + at, size - at, config, head, length, blocks ) ) {
			at++;

			continue;
		}

		if ( at + length > size )
			break;

		if ( first ) {
			decoder.config = config;
			out.rate = config.rate;
			out.channels = config.channels == 1 ? 1 : 2;
			first = false;
		}

		if ( config.rate_index != decoder.config.rate_index || config.channels != decoder.config.channels )
			break;

		aac_bits from;

		from.data = data + at + head;
		from.size = length - head;

		for ( int32_t b = 0; b < blocks; b++ ) {
			if ( !aac_block ( decoder, from ) ) {
				decoder.produced = 0;

				for ( int32_t c = 0; c < aac_max_channels; c++ )
					for ( int32_t i = 0; i < 2 * aac_frame_lines; i++ )
						decoder.output [ c ] [ i ] = 0.0f;
			}

			if ( decoder.sbr_mode == 1 ) {
				out.rate = 2 * decoder.config.rate;

				if ( decoder.config.channels == 1 )
					out.channels = 2;
			}

			aac_mix ( decoder, out.channels, out.samples );
			frames++;
			from.at = ( from.at + 7 ) & ~static_cast < int64_t > ( 7 );
		}

		at += length;
	}

	aac_release ( decoder );

	return frames > 0;
}

bool media::aac_packets ( const uint8_t* config, int64_t config_size, const base::list < const uint8_t* >& packets, const base::list < int32_t >& sizes, sound& out ) {
	aac_decoder decoder;

	if ( !aac_config_read ( config, config_size, decoder.config ) )
		return false;

	aac_prepare ( decoder );
	out.rate = decoder.config.rate;
	out.channels = decoder.config.channels == 1 ? 1 : 2;
	out.samples.clear ( );

	for ( int32_t p = 0; p < packets.count ( ); p++ ) {
		aac_bits from;

		from.data = packets [ p ];
		from.size = sizes [ p ];

		if ( !aac_block ( decoder, from ) ) {
			decoder.produced = 0;

			for ( int32_t c = 0; c < aac_max_channels; c++ )
				for ( int32_t i = 0; i < 2 * aac_frame_lines; i++ )
					decoder.output [ c ] [ i ] = 0.0f;
		}

		if ( decoder.sbr_mode == 1 ) {
			out.rate = 2 * decoder.config.rate;

			if ( decoder.config.channels == 1 )
				out.channels = 2;
		}

		aac_mix ( decoder, out.channels, out.samples );
	}

	aac_release ( decoder );

	return packets.count ( ) > 0;
}