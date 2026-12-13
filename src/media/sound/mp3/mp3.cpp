#include "media/sound/mp3/mp3.h"
#include "media/sound/mp3_tables/mp3_tables.h"
#include "base/math/math.h"
#include "base/memory/memory.h"

uint32_t media::mp3_take ( mp3_bits& from, int32_t count ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < count; i++ ) {
		int64_t byte = from.at >> 3;
		uint32_t bit = byte < from.size ? ( from.data [ byte ] >> ( 7 - ( from.at & 7 ) ) ) & 1u : 0u;

		value = ( value << 1 ) | bit;
		from.at++;
	}

	return value;
}

bool media::mp3_header_read ( const uint8_t* data, int64_t size, mp3_header& out ) {
	if ( size < 4 || data [ 0 ] != 0xFF || ( data [ 1 ] & 0xE0 ) != 0xE0 )
		return false;

	int32_t version = ( data [ 1 ] >> 3 ) & 3;
	int32_t layer = ( data [ 1 ] >> 1 ) & 3;
	int32_t rate = data [ 2 ] >> 4;
	int32_t frequency = ( data [ 2 ] >> 2 ) & 3;

	if ( version == 1 || layer != 1 || rate == 0 || rate == 15 || frequency == 3 )
		return false;

	out.version = version == 3 ? 0 : version == 2 ? 1 : 2;
	out.rate_index = out.version * 3 + frequency;
	out.rate = mp3_rates [ out.rate_index ];
	out.bitrate = mp3_bitrates [ out.version ? 1 : 0 ] [ rate ] * 1000;
	out.mode = data [ 3 ] >> 6;
	out.extension = ( data [ 3 ] >> 4 ) & 3;
	out.channels = out.mode == 3 ? 1 : 2;
	out.granules = out.version == 0 ? 2 : 1;
	out.side_bytes = out.version == 0 ? ( out.channels == 1 ? 17 : 32 ) : ( out.channels == 1 ? 9 : 17 );
	out.crc = !( data [ 1 ] & 1 );
	out.bytes = ( out.version == 0 ? 144 : 72 ) * out.bitrate / out.rate + ( ( data [ 2 ] >> 1 ) & 1 );

	return out.bytes >= 4 + ( out.crc ? 2 : 0 ) + out.side_bytes;
}

int64_t media::mp3_skip_tag ( const uint8_t* data, int64_t size ) {
	int64_t at = 0;

	while ( at + 10 <= size && data [ at ] == 'I' && data [ at + 1 ] == 'D' && data [ at + 2 ] == '3' ) {
		int64_t length = ( static_cast < int64_t > ( data [ at + 6 ] & 0x7F ) << 21 ) | ( ( data [ at + 7 ] & 0x7F ) << 14 ) | ( ( data [ at + 8 ] & 0x7F ) << 7 ) | ( data [ at + 9 ] & 0x7F );

		at += 10 + length + ( ( data [ at + 5 ] & 0x10 ) ? 10 : 0 );
	}

	return at;
}

bool media::mp3_info_frame ( const uint8_t* data, const mp3_header& header, int32_t& delay, int32_t& padding ) {
	int32_t at = 4 + ( header.crc ? 2 : 0 ) + header.side_bytes;

	if ( at + 36 <= header.bytes && data [ 36 ] == 'V' && data [ 37 ] == 'B' && data [ 38 ] == 'R' && data [ 39 ] == 'I' )
		return true;

	if ( at + 8 > header.bytes )
		return false;

	bool xing = data [ at ] == 'X' && data [ at + 1 ] == 'i' && data [ at + 2 ] == 'n' && data [ at + 3 ] == 'g';
	bool info = data [ at ] == 'I' && data [ at + 1 ] == 'n' && data [ at + 2 ] == 'f' && data [ at + 3 ] == 'o';

	if ( !xing && !info )
		return false;

	uint32_t flags = ( static_cast < uint32_t > ( data [ at + 4 ] ) << 24 ) | ( data [ at + 5 ] << 16 ) | ( data [ at + 6 ] << 8 ) | data [ at + 7 ];
	int32_t tag = at + 8 + ( flags & 1 ? 4 : 0 ) + ( flags & 2 ? 4 : 0 ) + ( flags & 4 ? 100 : 0 ) + ( flags & 8 ? 4 : 0 );

	if ( tag + 24 <= header.bytes ) {
		bool lame = data [ tag ] == 'L' && data [ tag + 1 ] == 'A' && data [ tag + 2 ] == 'M' && data [ tag + 3 ] == 'E';
		bool lavc = data [ tag ] == 'L' && data [ tag + 1 ] == 'a' && data [ tag + 2 ] == 'v' && ( data [ tag + 3 ] == 'c' || data [ tag + 3 ] == 'f' );

		if ( lame || lavc ) {
			delay = ( data [ tag + 21 ] << 4 ) | ( data [ tag + 22 ] >> 4 );
			padding = ( ( data [ tag + 22 ] & 15 ) << 8 ) | data [ tag + 23 ];
		}
	}

	return true;
}

void media::mp3_side_read ( mp3_bits& from, const mp3_header& header, mp3_side& out ) {
	bool first = header.version == 0;

	out.main_begin = static_cast < int32_t > ( mp3_take ( from, first ? 9 : 8 ) );
	mp3_take ( from, first ? ( header.channels == 1 ? 5 : 3 ) : ( header.channels == 1 ? 1 : 2 ) );

	if ( first )
		for ( int32_t ch = 0; ch < header.channels; ch++ )
			for ( int32_t band = 0; band < 4; band++ )
				out.share [ ch ] [ band ] = static_cast < int32_t > ( mp3_take ( from, 1 ) );

	for ( int32_t gr = 0; gr < header.granules; gr++ ) {
		for ( int32_t ch = 0; ch < header.channels; ch++ ) {
			mp3_granule& now = out.granules [ gr ] [ ch ];

			now = mp3_granule { };
			now.part23 = static_cast < int32_t > ( mp3_take ( from, 12 ) );
			now.big_values = base::least ( static_cast < int32_t > ( mp3_take ( from, 9 ) ), 288 );
			now.global_gain = static_cast < int32_t > ( mp3_take ( from, 8 ) );
			now.compress = static_cast < int32_t > ( mp3_take ( from, first ? 4 : 9 ) );
			now.switched = mp3_take ( from, 1 ) != 0;

			if ( now.switched ) {
				now.block_type = static_cast < int32_t > ( mp3_take ( from, 2 ) );
				now.mixed = mp3_take ( from, 1 ) != 0;

				for ( int32_t i = 0; i < 2; i++ )
					now.tables [ i ] = static_cast < int32_t > ( mp3_take ( from, 5 ) );

				for ( int32_t i = 0; i < 3; i++ )
					now.sub_gain [ i ] = static_cast < int32_t > ( mp3_take ( from, 3 ) );

				now.region0 = now.block_type == 2 && !now.mixed ? 8 : 7;
				now.region1 = 36;
			} else {
				for ( int32_t i = 0; i < 3; i++ )
					now.tables [ i ] = static_cast < int32_t > ( mp3_take ( from, 5 ) );

				now.region0 = static_cast < int32_t > ( mp3_take ( from, 4 ) );
				now.region1 = static_cast < int32_t > ( mp3_take ( from, 3 ) );
			}

			if ( first )
				now.preflag = mp3_take ( from, 1 ) != 0;

			now.scale_shift = mp3_take ( from, 1 ) != 0;
			now.quad_b = mp3_take ( from, 1 ) != 0;
		}
	}
}

void media::mp3_trees_build ( mp3_decoder& decoder ) {
	for ( int32_t t = 0; t < 34; t++ ) {
		base::list < int32_t >& nodes = decoder.trees [ t ];

		nodes.clear ( );

		if ( !mp3_codes [ t ] )
			continue;

		nodes.push ( 0 );
		nodes.push ( 0 );

		for ( int32_t c = 0; c < mp3_code_counts [ t ]; c++ ) {
			uint32_t packed = mp3_codes [ t ] [ c ];
			int32_t length = static_cast < int32_t > ( packed >> 27 );
			uint32_t code = ( packed >> 8 ) & 0x7FFFFu;
			int32_t value = static_cast < int32_t > ( packed & 0xFFu );
			int32_t node = 0;

			for ( int32_t b = length - 1; b >= 0; b-- ) {
				int32_t slot = node * 2 + static_cast < int32_t > ( ( code >> b ) & 1u );

				if ( b == 0 ) {
					nodes [ slot ] = -1 - value;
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
}

int32_t media::mp3_symbol ( const mp3_decoder& decoder, mp3_bits& from, int32_t table ) {
	int32_t tree = mp3_tree_of [ table ];

	if ( tree < 0 || decoder.trees [ tree ].empty ( ) )
		return -1;

	const base::list < int32_t >& nodes = decoder.trees [ tree ];
	int32_t node = 0;

	for ( int32_t step = 0; step < 24; step++ ) {
		int32_t next = nodes [ node * 2 + static_cast < int32_t > ( mp3_take ( from, 1 ) ) ];

		if ( next < 0 )
			return -1 - next;

		if ( next == 0 )
			return -1;

		node = next;
	}

	return -1;
}

void media::mp3_scales_long ( mp3_bits& from, const mp3_side& side, int32_t granule, int32_t channel, mp3_granule& now ) {
	int32_t first = mp3_slen [ now.compress ] [ 0 ];
	int32_t second = mp3_slen [ now.compress ] [ 1 ];

	for ( int32_t i = 0; i < 22; i++ )
		now.long_limits [ i ] = 7;

	for ( int32_t i = 0; i < 13; i++ )
		now.short_limits [ i ] = 7;

	if ( now.switched && now.block_type == 2 ) {
		int32_t from_band = 0;

		if ( now.mixed ) {
			for ( int32_t sfb = 0; sfb < 8; sfb++ )
				now.long_scales [ sfb ] = static_cast < int32_t > ( mp3_take ( from, first ) );

			from_band = 3;
		}

		for ( int32_t sfb = from_band; sfb < 12; sfb++ )
			for ( int32_t w = 0; w < 3; w++ )
				now.short_scales [ sfb ] [ w ] = static_cast < int32_t > ( mp3_take ( from, sfb < 6 ? first : second ) );

		return;
	}

	const int32_t edges [ 5 ] = { 0, 6, 11, 16, 21 };

	for ( int32_t group = 0; group < 4; group++ ) {
		bool reuse = granule == 1 && side.share [ channel ] [ group ];

		for ( int32_t sfb = edges [ group ]; sfb < edges [ group + 1 ]; sfb++ )
			now.long_scales [ sfb ] = reuse ? side.granules [ 0 ] [ channel ].long_scales [ sfb ] : static_cast < int32_t > ( mp3_take ( from, group < 2 ? first : second ) );
	}
}

void media::mp3_scales_lsf ( mp3_bits& from, const mp3_header& header, int32_t channel, mp3_granule& now ) {
	int32_t lengths [ 4 ] = { };
	int32_t table = 0;
	int32_t code = now.compress;

	if ( channel == 1 && ( header.extension & 1 ) && header.mode == 1 ) {
		int32_t half = code >> 1;

		now.intensity_half = ( code & 1 ) != 0;

		if ( half < 180 ) {
			lengths [ 0 ] = half / 36;
			lengths [ 1 ] = ( half % 36 ) / 6;
			lengths [ 2 ] = ( half % 36 ) % 6;
			table = 3;
		} else if ( half < 244 ) {
			half -= 180;
			lengths [ 0 ] = ( half % 64 ) >> 4;
			lengths [ 1 ] = ( half % 16 ) >> 2;
			lengths [ 2 ] = half % 4;
			table = 4;
		} else {
			half -= 244;
			lengths [ 0 ] = half / 3;
			lengths [ 1 ] = half % 3;
			table = 5;
		}
	} else if ( code < 400 ) {
		lengths [ 0 ] = ( code >> 4 ) / 5;
		lengths [ 1 ] = ( code >> 4 ) % 5;
		lengths [ 2 ] = ( code & 15 ) >> 2;
		lengths [ 3 ] = code & 3;
	} else if ( code < 500 ) {
		code -= 400;
		lengths [ 0 ] = ( code >> 2 ) / 5;
		lengths [ 1 ] = ( code >> 2 ) % 5;
		lengths [ 2 ] = code & 3;
		table = 1;
	} else {
		code -= 500;
		lengths [ 0 ] = code / 3;
		lengths [ 1 ] = code % 3;
		table = 2;
		now.preflag = true;
	}

	int32_t block = now.switched && now.block_type == 2 ? ( now.mixed ? 2 : 1 ) : 0;
	int32_t entry = 0;

	for ( int32_t i = 0; i < 22; i++ )
		now.long_limits [ i ] = -1;

	for ( int32_t i = 0; i < 13; i++ )
		now.short_limits [ i ] = -1;

	for ( int32_t part = 0; part < 4; part++ ) {
		int32_t bits = lengths [ part ];
		int32_t limit = ( 1 << bits ) - 1;

		for ( int32_t e = 0; e < mp3_partitions [ table ] [ block ] [ part ]; e++, entry++ ) {
			int32_t value = bits ? static_cast < int32_t > ( mp3_take ( from, bits ) ) : 0;

			if ( block == 0 || ( block == 2 && entry < 6 ) ) {
				if ( entry < 22 ) {
					now.long_scales [ entry ] = value;
					now.long_limits [ entry ] = limit;
				}

				continue;
			}

			int32_t index = block == 2 ? entry - 6 : entry;
			int32_t sfb = ( block == 2 ? 3 : 0 ) + index / 3;

			if ( sfb < 13 ) {
				now.short_scales [ sfb ] [ index % 3 ] = value;
				now.short_limits [ sfb ] = limit;
			}
		}
	}
}

int32_t media::mp3_band_start ( const uint8_t* widths, int32_t band, int32_t count ) {
	int32_t start = 0;

	for ( int32_t i = 0; i < band && i < count; i++ )
		start += widths [ i ];

	return start;
}

int32_t media::mp3_huffman ( const mp3_decoder& decoder, mp3_bits& from, const mp3_header& header, const mp3_granule& now, int64_t end, int32_t* values ) {
	const uint8_t* widths = mp3_long_widths [ header.rate_index ];
	int32_t first_edge = 0;
	int32_t second_edge = mp3_lines;

	if ( now.switched ) {
		first_edge = now.block_type == 2 ? ( header.rate_index == 8 ? 72 : 36 ) : mp3_band_start ( widths, 8, 22 );
	} else {
		first_edge = mp3_band_start ( widths, now.region0 + 1, 22 );
		second_edge = mp3_band_start ( widths, now.region0 + now.region1 + 2, 22 );
	}

	int32_t count = base::least ( now.big_values * 2, mp3_lines );
	int32_t at = 0;

	for ( ; at < count; at += 2 ) {
		int32_t table = now.tables [ at < first_edge ? 0 : at < second_edge ? 1 : 2 ];
		int32_t x = 0;
		int32_t y = 0;

		if ( table ) {
			int32_t value = mp3_symbol ( decoder, from, table );

			if ( value < 0 )
				break;

			x = value >> 4;
			y = value & 15;

			int32_t extra = mp3_linbits [ table ];

			if ( extra && x == 15 )
				x += static_cast < int32_t > ( mp3_take ( from, extra ) );

			if ( x && mp3_take ( from, 1 ) )
				x = -x;

			if ( extra && y == 15 )
				y += static_cast < int32_t > ( mp3_take ( from, extra ) );

			if ( y && mp3_take ( from, 1 ) )
				y = -y;
		}

		values [ at ] = x;
		values [ at + 1 ] = y;
	}

	while ( from.at < end && at + 4 <= mp3_lines ) {
		int32_t value = mp3_symbol ( decoder, from, now.quad_b ? 33 : 32 );

		if ( value < 0 )
			break;

		int32_t quad [ 4 ] = { ( value >> 3 ) & 1, ( value >> 2 ) & 1, ( value >> 1 ) & 1, value & 1 };

		for ( int32_t k = 0; k < 4; k++ )
			if ( quad [ k ] && mp3_take ( from, 1 ) )
				quad [ k ] = -quad [ k ];

		if ( from.at > end )
			break;

		for ( int32_t k = 0; k < 4; k++ )
			values [ at + k ] = quad [ k ];

		at += 4;
	}

	for ( int32_t i = at; i < mp3_lines; i++ )
		values [ i ] = 0;

	return at;
}

int32_t media::mp3_short_start ( const mp3_header& header, const mp3_granule& now ) {
	if ( !now.switched || now.block_type != 2 )
		return mp3_lines;

	return now.mixed ? 3 * mp3_band_start ( mp3_short_widths [ header.rate_index ], 3, 13 ) : 0;
}

void media::mp3_requantize ( const mp3_decoder& decoder, const mp3_header& header, const mp3_granule& now, const int32_t* values, int32_t filled, float* lines ) {
	const uint8_t* long_widths = mp3_long_widths [ header.rate_index ];
	const uint8_t* short_widths = mp3_short_widths [ header.rate_index ];
	double multiplier = now.scale_shift ? 1.0 : 0.5;
	double ln2 = 0.6931471805599453;
	int32_t short_from = mp3_short_start ( header, now );
	int32_t biggest = decoder.powers.count ( ) - 1;
	int32_t at = 0;

	for ( int32_t i = 0; i < mp3_lines; i++ )
		lines [ i ] = 0.0f;

	for ( int32_t sfb = 0; sfb < 22 && at < short_from && at < filled; sfb++ ) {
		double power = 0.25 * static_cast < double > ( now.global_gain - 210 ) - multiplier * static_cast < double > ( now.long_scales [ sfb ] + ( now.preflag ? mp3_pretab [ sfb ] : 0 ) );
		float gain = static_cast < float > ( base::exponent_wide ( power * ln2 ) );

		for ( int32_t i = 0; i < long_widths [ sfb ] && at < mp3_lines; i++, at++ ) {
			int32_t value = values [ at ];
			int32_t size = base::least ( value < 0 ? -value : value, biggest );
			float magnitude = decoder.powers [ size ] * gain;

			lines [ at ] = value < 0 ? -magnitude : magnitude;
		}
	}

	if ( short_from >= mp3_lines )
		return;

	at = short_from;

	for ( int32_t sfb = now.mixed ? 3 : 0; sfb < 13 && at < filled; sfb++ ) {
		for ( int32_t w = 0; w < 3; w++ ) {
			double power = 0.25 * static_cast < double > ( now.global_gain - 210 - 8 * now.sub_gain [ w ] ) - multiplier * static_cast < double > ( now.short_scales [ sfb ] [ w ] );
			float gain = static_cast < float > ( base::exponent_wide ( power * ln2 ) );

			for ( int32_t i = 0; i < short_widths [ sfb ] && at < mp3_lines; i++, at++ ) {
				int32_t value = values [ at ];
				int32_t size = base::least ( value < 0 ? -value : value, biggest );
				float magnitude = decoder.powers [ size ] * gain;

				lines [ at ] = value < 0 ? -magnitude : magnitude;
			}
		}
	}
}

void media::mp3_intensity_line ( const mp3_header& header, const mp3_granule& right, int32_t position, bool legal, float* left, float* other ) {
	if ( !legal )
		return;

	double keep_left = 1.0;
	double keep_right = 1.0;

	if ( header.version == 0 ) {
		double angle = static_cast < double > ( position ) * 3.141592653589793 / 12.0;
		double s = base::sine_wide ( angle );
		double c = base::cosine_wide ( angle );

		keep_left = s / ( s + c );
		keep_right = c / ( s + c );
	} else if ( position ) {
		double step = right.intensity_half ? 0.7071067811865476 : 0.8408964152537145;
		double scale = base::power_wide ( step, static_cast < double > ( ( position + 1 ) / 2 ) );

		if ( position & 1 )
			keep_left = scale;
		else
			keep_right = scale;
	}

	float value = *left;

	*left = static_cast < float > ( value * keep_left );
	*other = static_cast < float > ( value * keep_right );
}

void media::mp3_stereo ( mp3_decoder& decoder, const mp3_header& header, const mp3_granule& right ) {
	if ( header.mode != 1 || !header.extension )
		return;

	bool middle = ( header.extension & 2 ) != 0;
	bool intensity = ( header.extension & 1 ) != 0;
	float* l = decoder.spectrum [ 0 ];
	float* r = decoder.spectrum [ 1 ];
	int32_t positions [ mp3_lines ];
	bool legal [ mp3_lines ];
	const uint8_t* long_widths = mp3_long_widths [ header.rate_index ];
	const uint8_t* short_widths = mp3_short_widths [ header.rate_index ];

	for ( int32_t i = 0; i < mp3_lines; i++ ) {
		positions [ i ] = -1;
		legal [ i ] = false;
	}

	if ( intensity ) {
		bool shorts = right.switched && right.block_type == 2;
		int32_t short_from = mp3_short_start ( header, right );
		int32_t widest = 0;

		if ( shorts ) {
			for ( int32_t w = 0; w < 3; w++ ) {
				int32_t lowest = right.mixed ? 3 : 0;
				int32_t bound = lowest;

				for ( int32_t sfb = 12; sfb >= lowest && bound == lowest; sfb-- ) {
					int32_t start = 3 * mp3_band_start ( short_widths, sfb, 13 ) + w * short_widths [ sfb ];

					for ( int32_t f = 0; f < short_widths [ sfb ]; f++ ) {
						if ( r [ start + f ] != 0.0f ) {
							bound = sfb + 1;

							break;
						}
					}
				}

				widest = base::most ( widest, bound );

				for ( int32_t sfb = bound; sfb < 13; sfb++ ) {
					if ( sfb == 12 && bound == 12 )
						break;

					int32_t from_band = sfb < 12 ? sfb : 11;
					int32_t start = 3 * mp3_band_start ( short_widths, sfb, 13 ) + w * short_widths [ sfb ];
					int32_t position = right.short_scales [ from_band ] [ w ];

					for ( int32_t f = 0; f < short_widths [ sfb ]; f++ ) {
						positions [ start + f ] = position;
						legal [ start + f ] = position != right.short_limits [ from_band ];
					}
				}
			}
		}

		if ( !shorts || ( right.mixed && widest <= 3 ) ) {
			int32_t end = shorts ? short_from : mp3_lines;
			int32_t last = -1;

			for ( int32_t i = end - 1; i >= 0 && last < 0; i-- )
				if ( r [ i ] != 0.0f )
					last = i;

			int32_t bound = 0;

			while ( last >= 0 && bound < 22 && mp3_band_start ( long_widths, bound + 1, 22 ) <= last )
				bound++;

			if ( last >= 0 )
				bound++;

			for ( int32_t sfb = bound; sfb < 22; sfb++ ) {
				int32_t start = mp3_band_start ( long_widths, sfb, 22 );

				if ( start >= end || ( sfb == 21 && bound == 21 ) )
					break;

				int32_t from_band = sfb < 21 ? sfb : 20;
				int32_t position = right.long_scales [ from_band ];

				for ( int32_t f = 0; f < long_widths [ sfb ] && start + f < end; f++ ) {
					positions [ start + f ] = position;
					legal [ start + f ] = position != right.long_limits [ from_band ];
				}
			}
		}
	}

	for ( int32_t i = 0; i < mp3_lines; i++ ) {
		if ( positions [ i ] >= 0 && legal [ i ] ) {
			mp3_intensity_line ( header, right, positions [ i ], true, l + i, r + i );
		} else if ( middle ) {
			float sum = l [ i ];
			float difference = r [ i ];

			l [ i ] = ( sum + difference ) * 0.70710678118654752f;
			r [ i ] = ( sum - difference ) * 0.70710678118654752f;
		}
	}
}

void media::mp3_reorder ( const mp3_header& header, const mp3_granule& now, float* lines ) {
	if ( !now.switched || now.block_type != 2 )
		return;

	const uint8_t* widths = mp3_short_widths [ header.rate_index ];
	float kept [ mp3_lines ];

	base::copy ( kept, lines, sizeof ( kept ) );

	for ( int32_t sfb = now.mixed ? 3 : 0; sfb < 13; sfb++ ) {
		int32_t start = 3 * mp3_band_start ( widths, sfb, 13 );
		int32_t width = widths [ sfb ];

		for ( int32_t w = 0; w < 3; w++ )
			for ( int32_t f = 0; f < width && start + 3 * f + w < mp3_lines; f++ )
				lines [ start + 3 * f + w ] = kept [ start + w * width + f ];
	}
}

void media::mp3_antialias ( const mp3_decoder& decoder, const mp3_granule& now, float* lines ) {
	int32_t bounds = 31;

	if ( now.switched && now.block_type == 2 ) {
		if ( !now.mixed )
			return;

		bounds = 1;
	}

	for ( int32_t sb = 1; sb <= bounds; sb++ ) {
		for ( int32_t i = 0; i < 8; i++ ) {
			float low = lines [ 18 * sb - 1 - i ];
			float high = lines [ 18 * sb + i ];

			lines [ 18 * sb - 1 - i ] = low * decoder.alias_keep [ i ] - high * decoder.alias_mix [ i ];
			lines [ 18 * sb + i ] = high * decoder.alias_keep [ i ] + low * decoder.alias_mix [ i ];
		}
	}
}

void media::mp3_prepare ( mp3_decoder& decoder ) {
	mp3_trees_build ( decoder );
	mp3_synth_prepare ( decoder.synth );
	decoder.powers.resize ( 8207 );

	for ( int32_t i = 0; i < 8207; i++ )
		decoder.powers [ i ] = static_cast < float > ( base::power_wide ( static_cast < double > ( i ), 4.0 / 3.0 ) );

	for ( int32_t i = 0; i < 8; i++ ) {
		double c = static_cast < double > ( mp3_alias [ i ] );
		double root = base::power_wide ( 1.0 + c * c, -0.5 );

		decoder.alias_keep [ i ] = static_cast < float > ( root );
		decoder.alias_mix [ i ] = static_cast < float > ( c * root );
	}
}

bool media::mp3_frame ( mp3_decoder& decoder, const uint8_t* frame, const mp3_header& header, float* out ) {
	int32_t head = 4 + ( header.crc ? 2 : 0 );
	mp3_bits side_bits;
	mp3_side side;

	side_bits.data = frame + head;
	side_bits.size = header.side_bytes;
	mp3_side_read ( side_bits, header, side );

	int32_t main_size = header.bytes - head - header.side_bytes;
	int64_t before = decoder.reservoir.count ( );
	bool ready = side.main_begin <= before;

	for ( int32_t i = 0; i < main_size; i++ )
		decoder.reservoir.push ( frame [ head + header.side_bytes + i ] );

	mp3_bits bits;

	bits.data = decoder.reservoir.data ( );
	bits.size = decoder.reservoir.count ( );
	bits.at = ( before - side.main_begin ) * 8;

	for ( int32_t gr = 0; gr < header.granules; gr++ ) {
		for ( int32_t ch = 0; ch < header.channels; ch++ ) {
			mp3_granule& now = side.granules [ gr ] [ ch ];
			int32_t values [ mp3_lines ];

			if ( !ready ) {
				for ( int32_t i = 0; i < mp3_lines; i++ )
					decoder.spectrum [ ch ] [ i ] = 0.0f;

				continue;
			}

			int64_t end = bits.at + now.part23;

			if ( header.version == 0 )
				mp3_scales_long ( bits, side, gr, ch, now );
			else
				mp3_scales_lsf ( bits, header, ch, now );

			int32_t filled = mp3_huffman ( decoder, bits, header, now, end, values );

			bits.at = end;
			mp3_requantize ( decoder, header, now, values, filled, decoder.spectrum [ ch ] );
			decoder.filled [ ch ] = filled;
		}

		if ( header.channels == 2 && ready )
			mp3_stereo ( decoder, header, side.granules [ gr ] [ 1 ] );

		for ( int32_t ch = 0; ch < header.channels; ch++ ) {
			const mp3_granule& now = side.granules [ gr ] [ ch ];
			bool shorts = now.switched && now.block_type == 2;
			int32_t long_end = shorts && now.mixed ? ( header.rate_index == 8 ? 4 : 2 ) : 0;

			mp3_reorder ( header, now, decoder.spectrum [ ch ] );
			mp3_antialias ( decoder, now, decoder.spectrum [ ch ] );
			mp3_hybrid ( decoder.synth, ch, decoder.spectrum [ ch ], now.switched ? now.block_type : 0, long_end, decoder.times );
			mp3_polyphase ( decoder.synth, ch, decoder.times, out + gr * mp3_lines * header.channels + ch, header.channels );
		}
	}

	int32_t extra = decoder.reservoir.count ( ) - mp3_reservoir_keep;

	if ( extra > 0 ) {
		base::copy ( decoder.reservoir.data ( ), decoder.reservoir.data ( ) + extra, static_cast < size_t > ( mp3_reservoir_keep ) );
		decoder.reservoir.resize ( mp3_reservoir_keep );
	}

	return true;
}

bool media::mp3_is ( const uint8_t* data, int64_t size ) {
	int64_t at = mp3_skip_tag ( data, size );
	mp3_header first;
	mp3_header second;

	if ( at > 0 && at < size && mp3_header_read ( data + at, size - at, first ) )
		return true;

	if ( !mp3_header_read ( data + at, size - at, first ) )
		return false;

	return at + first.bytes == size || mp3_header_read ( data + at + first.bytes, size - at - first.bytes, second );
}

bool media::mp3_read ( const uint8_t* data, int64_t size, sound& out ) {
	mp3_decoder decoder;
	mp3_header header;
	base::list < float > block;
	int64_t at = mp3_skip_tag ( data, size );
	int64_t end = size;
	int32_t delay = -1;
	int32_t padding = 0;
	int32_t frames = 0;
	bool first = true;

	if ( size >= 128 && data [ size - 128 ] == 'T' && data [ size - 127 ] == 'A' && data [ size - 126 ] == 'G' )
		end = size - 128;

	mp3_prepare ( decoder );
	out.samples.clear ( );
	block.resize ( mp3_lines * 2 * 2 );

	while ( at + 4 <= end ) {
		if ( !mp3_header_read ( data + at, end - at, header ) ) {
			at++;

			continue;
		}

		if ( at + header.bytes > end )
			break;

		if ( first ) {
			first = false;
			out.rate = header.rate;
			out.channels = header.channels;

			if ( mp3_info_frame ( data + at, header, delay, padding ) ) {
				at += header.bytes;

				continue;
			}
		}

		if ( header.rate != out.rate || header.channels != out.channels )
			break;

		mp3_frame ( decoder, data + at, header, block.data ( ) );

		int32_t count = header.granules * mp3_lines * header.channels;

		for ( int32_t i = 0; i < count; i++ )
			out.samples.push ( block [ i ] );

		frames++;
		at += header.bytes;
	}

	if ( !frames )
		return false;

	if ( delay >= 0 ) {
		int64_t total = out.samples.count ( ) / out.channels;
		int64_t begin = base::least ( static_cast < int64_t > ( delay + mp3_decoder_delay ), total );
		int64_t finish = base::clamp ( total - padding + mp3_decoder_delay, begin, total );
		int64_t kept = ( finish - begin ) * out.channels;

		base::copy ( out.samples.data ( ), out.samples.data ( ) + begin * out.channels, static_cast < size_t > ( kept ) * sizeof ( float ) );
		out.samples.resize ( static_cast < int32_t > ( kept ) );
	}

	return true;
}