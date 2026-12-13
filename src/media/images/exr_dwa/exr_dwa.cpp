#include "media/images/exr_dwa/exr_dwa.h"
#include "media/pack/deflate/deflate.h"
#include "base/math/math.h"
#include "base/memory/memory.h"
#include "base/strings/strings.h"

uint16_t media::exr_dwa_half ( float value ) {
	uint32_t bits = 0;

	base::copy ( &bits, &value, 4 );

	uint32_t sign = ( bits >> 16 ) & 0x8000u;
	uint32_t size = bits & 0x7FFFFFFFu;

	if ( size >= 0x7F800000u )
		return static_cast < uint16_t > ( sign | 0x7C00u | ( size > 0x7F800000u ? 0x200u : 0u ) );

	if ( size >= 0x477FF000u )
		return static_cast < uint16_t > ( sign | 0x7C00u );

	if ( size < 0x38800000u ) {
		if ( size <= 0x33000000u )
			return static_cast < uint16_t > ( sign );

		uint32_t shift = 126u - ( size >> 23 );
		uint32_t part = ( size & 0x7FFFFFu ) | 0x800000u;
		uint32_t made = part >> shift;
		uint32_t rest = part & ( ( 1u << shift ) - 1u );
		uint32_t middle = 1u << ( shift - 1u );

		if ( rest > middle || ( rest == middle && ( made & 1u ) ) )
			made++;

		return static_cast < uint16_t > ( sign | made );
	}

	uint32_t made = ( size - 0x38000000u ) >> 13;
	uint32_t rest = size & 0x1FFFu;

	if ( rest > 0x1000u || ( rest == 0x1000u && ( made & 1u ) ) )
		made++;

	return static_cast < uint16_t > ( sign | made );
}

uint16_t media::exr_dwa_linear ( uint16_t half ) {
	if ( !half || ( half & 0x7C00u ) == 0x7C00u )
		return 0;

	float value = exr_half_to_float ( half );
	double size = value < 0.0f ? -static_cast < double > ( value ) : static_cast < double > ( value );
	double made = size <= 1.0 ? base::power_wide ( size, static_cast < double > ( 2.2f ) ) : base::power_wide ( 9.02501329156, size - 1.0 );
	float single = static_cast < float > ( value < 0.0f ? -made : made );

	return exr_dwa_half ( single );
}

void media::exr_dwa_table ( base::list < uint16_t >& out ) {
	out.resize ( 65536 );

	for ( int32_t i = 0; i < 65536; i++ )
		out [ i ] = exr_dwa_linear ( static_cast < uint16_t > ( i ) );
}

bool media::exr_dwa_rules ( const uint8_t* data, int32_t size, base::list < exr_dwa_rule >& rules ) {
	int32_t at = 0;

	while ( at < size ) {
		exr_dwa_rule& rule = rules.emplace ( );
		int32_t length = 0;

		while ( at + length < size && data [ at + length ] && length <= exr_dwa_suffix_limit )
			length++;

		if ( length > exr_dwa_suffix_limit || at + length + 3 > size )
			return false;

		base::copy ( rule.suffix, data + at, static_cast < size_t > ( length ) );
		rule.suffix [ length ] = 0;
		at += length + 1;

		uint8_t value = data [ at ];

		rule.kind = data [ at + 1 ];
		rule.set = ( value >> 4 ) - 1;
		rule.scheme = ( value >> 2 ) & 3;
		rule.any_case = ( value & 1 ) != 0;
		at += 2;

		if ( rule.set > 2 || rule.scheme > exr_dwa_runs || rule.kind > 2 )
			return false;
	}

	return true;
}

void media::exr_dwa_legacy ( base::list < exr_dwa_rule >& rules ) {
	for ( int32_t i = 0; i < 11; i++ ) {
		for ( int32_t kind = 1; kind <= 2; kind++ ) {
			exr_dwa_rule& rule = rules.emplace ( );

			base::copy ( rule.suffix, exr_dwa_legacy_names [ i ], static_cast < size_t > ( base::length ( exr_dwa_legacy_names [ i ] ) + 1 ) );
			rule.scheme = exr_dwa_dct;
			rule.kind = kind;
			rule.set = exr_dwa_legacy_sets [ i ];
			rule.any_case = true;
		}
	}

	for ( int32_t kind = 0; kind <= 2; kind++ ) {
		exr_dwa_rule& rule = rules.emplace ( );

		rule.suffix [ 0 ] = 'a';
		rule.scheme = exr_dwa_runs;
		rule.kind = kind;
		rule.any_case = true;
	}
}

const char* media::exr_dwa_suffix ( const char* name ) {
	const char* suffix = name;

	for ( const char* at = name; *at; at++ )
		if ( *at == '.' )
			suffix = at + 1;

	return suffix;
}

bool media::exr_dwa_match ( const exr_dwa_rule& rule, const char* suffix, int32_t kind ) {
	if ( rule.kind != kind )
		return false;

	return rule.any_case ? base::equal_loose ( suffix, rule.suffix ) : base::equal ( suffix, rule.suffix );
}

bool media::exr_dwa_block ( exr_dwa_coder& coder, uint16_t* zig, int32_t& last ) {
	int32_t at = 1;

	last = 0;

	while ( at < 64 ) {
		if ( coder.ac >= coder.ac_end )
			return false;

		uint16_t value = *coder.ac++;

		if ( ( value & 0xFF00u ) == 0xFF00u ) {
			int32_t run = value & 0xFF;

			at += run ? run : 64;
		} else {
			last = at;
			zig [ at++ ] = value;
		}
	}

	return true;
}

void media::exr_dwa_inverse ( float* data ) {
	for ( int32_t row = 0; row < 8; row++ ) {
		float* line = data + row * 8;
		float in [ 8 ];

		base::copy ( in, line, sizeof ( in ) );

		for ( int32_t k = 0; k < 4; k++ ) {
			const float* even = exr_dwa_even + k * 4;
			const float* odd = exr_dwa_odd + k * 4;
			float e0 = in [ 0 ] * even [ 0 ];
			float e1 = in [ 2 ] * even [ 1 ];
			float e2 = in [ 4 ] * even [ 2 ];
			float e3 = in [ 6 ] * even [ 3 ];
			float o0 = in [ 1 ] * odd [ 0 ];
			float o1 = in [ 3 ] * odd [ 1 ];
			float o2 = in [ 5 ] * odd [ 2 ];
			float o3 = in [ 7 ] * odd [ 3 ];
			float even_front = e0 + e1;
			float even_back = e2 + e3;
			float odd_front = o0 + o1;
			float odd_back = o2 + o3;
			float even_sum = even_front + even_back;
			float odd_sum = odd_front + odd_back;

			line [ k ] = even_sum + odd_sum;
			line [ 7 - k ] = even_sum - odd_sum;
		}
	}

	float a = exr_dwa_even [ 0 ];
	float b = exr_dwa_odd [ 0 ];
	float c = exr_dwa_even [ 1 ];
	float d = exr_dwa_odd [ 1 ];
	float e = exr_dwa_odd [ 2 ];
	float f = exr_dwa_even [ 3 ];
	float g = exr_dwa_odd [ 3 ];

	for ( int32_t column = 0; column < 8; column++ ) {
		float r [ 8 ];

		for ( int32_t i = 0; i < 8; i++ )
			r [ i ] = data [ i * 8 + column ];

		float b1 = b * r [ 1 ];
		float d3 = d * r [ 3 ];
		float e5 = e * r [ 5 ];
		float g7 = g * r [ 7 ];
		float o0_front = b1 + d3;
		float o0_back = e5 + g7;
		float o0 = o0_front + o0_back;
		float d1 = d * r [ 1 ];
		float g3 = g * r [ 3 ];
		float b5 = b * r [ 5 ];
		float e7 = e * r [ 7 ];
		float o1_mid = g3 + b5;
		float o1_front = d1 - o1_mid;
		float o1 = o1_front - e7;
		float e1 = e * r [ 1 ];
		float b3 = b * r [ 3 ];
		float g5 = g * r [ 5 ];
		float d7 = d * r [ 7 ];
		float o2_front = e1 - b3;
		float o2_mid = o2_front + g5;
		float o2 = o2_mid + d7;
		float g1 = g * r [ 1 ];
		float e3 = e * r [ 3 ];
		float d5 = d * r [ 5 ];
		float b7 = b * r [ 7 ];
		float o3_front = g1 + d5;
		float o3_back = e3 + b7;
		float o3 = o3_front - o3_back;
		float a0 = a * r [ 0 ];
		float a4 = a * r [ 4 ];
		float t0 = a0 + a4;
		float t1 = a0 - a4;
		float c2 = c * r [ 2 ];
		float f6 = f * r [ 6 ];
		float u = c2 + f6;
		float f2 = f * r [ 2 ];
		float c6 = c * r [ 6 ];
		float v = f2 - c6;
		float e_0 = t0 + u;
		float e_3 = t0 - u;
		float e_1 = t1 + v;
		float e_2 = t1 - v;

		data [ column ] = e_0 + o0;
		data [ 8 + column ] = e_1 + o1;
		data [ 16 + column ] = e_2 + o2;
		data [ 24 + column ] = e_3 + o3;
		data [ 32 + column ] = e_3 - o3;
		data [ 40 + column ] = e_2 - o2;
		data [ 48 + column ] = e_1 - o1;
		data [ 56 + column ] = e_0 - o0;
	}
}

bool media::exr_dwa_decode ( exr_dwa_coder& coder, const int32_t* slots, int32_t count, const exr_reader& from, int32_t width, int32_t rows, bool lut, base::list < base::list < uint8_t > >& planes ) {
	int32_t blocks_x = ( width + 7 ) / 8;
	int32_t blocks_y = ( rows + 7 ) / 8;
	int64_t per_plane = static_cast < int64_t > ( blocks_x ) * blocks_y;

	if ( coder.dc_end - coder.dc < per_plane * count )
		return false;

	const uint16_t* dc [ 3 ] = { };
	float values [ 3 ] [ 64 ];

	for ( int32_t i = 0; i < count; i++ )
		dc [ i ] = coder.dc + per_plane * i;

	for ( int32_t by = 0; by < blocks_y; by++ ) {
		for ( int32_t bx = 0; bx < blocks_x; bx++ ) {
			for ( int32_t i = 0; i < count; i++ ) {
				uint16_t zig [ 64 ] = { };
				int32_t last = 0;

				zig [ 0 ] = *dc [ i ]++;

				if ( !exr_dwa_block ( coder, zig, last ) )
					return false;

				if ( !last ) {
					float flat = exr_half_to_float ( zig [ 0 ] ) * 3.535536e-01f;

					flat = flat * 3.535536e-01f;

					for ( int32_t k = 0; k < 64; k++ )
						values [ i ] [ k ] = flat;
				} else {
					for ( int32_t k = 0; k < 64; k++ )
						values [ i ] [ k ] = exr_half_to_float ( zig [ exr_dwa_zigzag [ k ] ] );

					exr_dwa_inverse ( values [ i ] );
				}
			}

			if ( count == 3 ) {
				for ( int32_t k = 0; k < 64; k++ ) {
					float y = values [ 0 ] [ k ];
					float blue = values [ 1 ] [ k ];
					float red = values [ 2 ] [ k ];
					float red_part = 1.5747f * red;
					float green_blue = blue * -0.1873f;
					float green_red = red * -0.4682f;
					float green_first = green_blue + y;
					float blue_part = 1.8556f * blue;

					values [ 0 ] [ k ] = y + red_part;
					values [ 1 ] [ k ] = green_first + green_red;
					values [ 2 ] [ k ] = blue_part + y;
				}
			}

			for ( int32_t i = 0; i < count; i++ ) {
				const exr_channel& channel = from.channels [ slots [ i ] ];
				int32_t bytes = channel.kind == 1 ? 2 : 4;
				uint8_t* plane = planes [ slots [ i ] ].data ( );

				for ( int32_t y = 0; y < 8 && by * 8 + y < rows; y++ ) {
					for ( int32_t x = 0; x < 8 && bx * 8 + x < width; x++ ) {
						uint16_t half = exr_dwa_half ( values [ i ] [ y * 8 + x ] );

						if ( lut )
							half = coder.to_linear [ half ];

						uint8_t* put = plane + ( static_cast < int64_t > ( by * 8 + y ) * width + bx * 8 + x ) * bytes;

						if ( bytes == 2 ) {
							put [ 0 ] = static_cast < uint8_t > ( half );
							put [ 1 ] = static_cast < uint8_t > ( half >> 8 );
						} else {
							float wide = exr_half_to_float ( half );

							base::copy ( put, &wide, 4 );
						}
					}
				}
			}
		}
	}

	coder.dc += per_plane * count;

	return true;
}

bool media::exr_unpack_dwa ( const uint8_t* data, int32_t size, const exr_reader& from, int32_t width, int32_t rows, base::list < uint8_t >& out ) {
	uint64_t counts [ exr_dwa_counts ] = { };
	base::list < exr_dwa_rule > rules;
	base::list < exr_dwa_group > groups;
	base::list < int32_t > schemes;
	base::list < bool > done;
	base::list < uint8_t > kept;
	base::list < uint8_t > packed_runs;
	base::list < uint8_t > runs;
	base::list < uint8_t > bytes;
	base::list < uint8_t > dc_bytes;
	base::list < uint16_t > ac;
	base::list < uint16_t > dc;
	base::list < base::list < uint8_t > > planes;

	if ( size < exr_dwa_counts * 8 || from.to_linear.count ( ) != 65536 )
		return false;

	for ( int32_t i = 0; i < exr_dwa_counts; i++ ) {
		for ( int32_t b = 7; b >= 0; b-- )
			counts [ i ] = ( counts [ i ] << 8 ) | data [ i * 8 + b ];

		if ( counts [ i ] > 0x7FFFFFFFull )
			return false;
	}

	int64_t version = static_cast < int64_t > ( counts [ 0 ] );
	int64_t kept_size = static_cast < int64_t > ( counts [ 1 ] );
	int64_t kept_packed = static_cast < int64_t > ( counts [ 2 ] );
	int64_t ac_packed = static_cast < int64_t > ( counts [ 3 ] );
	int64_t dc_packed = static_cast < int64_t > ( counts [ 4 ] );
	int64_t runs_packed = static_cast < int64_t > ( counts [ 5 ] );
	int64_t runs_size = static_cast < int64_t > ( counts [ 6 ] );
	int64_t runs_raw = static_cast < int64_t > ( counts [ 7 ] );
	int64_t ac_count = static_cast < int64_t > ( counts [ 8 ] );
	int64_t dc_count = static_cast < int64_t > ( counts [ 9 ] );
	int64_t ac_packing = static_cast < int64_t > ( counts [ 10 ] );
	int64_t at = exr_dwa_counts * 8;

	if ( version > 2 )
		return false;

	if ( version < 2 ) {
		exr_dwa_legacy ( rules );
	} else {
		if ( at + 2 > size )
			return false;

		int32_t rule_size = data [ at ] | ( data [ at + 1 ] << 8 );

		if ( rule_size < 2 || at + rule_size > size || !exr_dwa_rules ( data + at + 2, rule_size - 2, rules ) )
			return false;

		at += rule_size;
	}

	if ( at + kept_packed + ac_packed + dc_packed + runs_packed > size )
		return false;

	const uint8_t* kept_at = data + at;
	const uint8_t* ac_at = kept_at + kept_packed;
	const uint8_t* dc_at = ac_at + ac_packed;
	const uint8_t* runs_at = dc_at + dc_packed;

	for ( int32_t c = 0; c < from.channels.count ( ); c++ ) {
		const exr_channel& channel = from.channels [ c ];
		const char* suffix = exr_dwa_suffix ( channel.name );
		int32_t length = static_cast < int32_t > ( suffix - channel.name );
		int32_t group = -1;
		int32_t scheme = exr_dwa_kept;

		for ( int32_t i = 0; i < groups.count ( ) && group < 0; i++ )
			if ( groups [ i ].length == length && base::same ( groups [ i ].prefix, channel.name, static_cast < size_t > ( length ) ) )
				group = i;

		if ( group < 0 ) {
			exr_dwa_group& made = groups.emplace ( );

			made.prefix = channel.name;
			made.length = length;
			group = groups.count ( ) - 1;
		}

		for ( const exr_dwa_rule& rule : rules ) {
			if ( !exr_dwa_match ( rule, suffix, channel.kind ) )
				continue;

			scheme = rule.scheme;

			if ( rule.set >= 0 )
				groups [ group ].slots [ rule.set ] = c;
		}

		schemes.push ( scheme );
		done.push ( false );

		base::list < uint8_t >& plane = planes.emplace ( );

		plane.resize ( width * rows * ( channel.kind == 1 ? 2 : 4 ) );
	}

	if ( kept_packed > 0 ) {
		if ( !zlib_unpack ( kept_at, kept_packed, kept ) || kept.count ( ) != kept_size )
			return false;
	} else if ( kept_size ) {
		return false;
	}

	if ( ac_packed > 0 ) {
		if ( ac_packing == 0 ) {
			if ( !exr_piz_symbols ( ac_at, static_cast < int32_t > ( ac_packed ), ac, static_cast < int32_t > ( ac_count ) ) )
				return false;
		} else if ( ac_packing == 1 ) {
			if ( !zlib_unpack ( ac_at, ac_packed, bytes ) || bytes.count ( ) != ac_count * 2 )
				return false;

			ac.resize ( static_cast < int32_t > ( ac_count ) );

			for ( int64_t i = 0; i < ac_count; i++ )
				ac [ i ] = static_cast < uint16_t > ( bytes [ i * 2 ] | ( bytes [ i * 2 + 1 ] << 8 ) );
		} else {
			return false;
		}
	}

	if ( dc_packed > 0 ) {
		if ( !zlib_unpack ( dc_at, dc_packed, dc_bytes ) || dc_bytes.count ( ) != dc_count * 2 )
			return false;

		exr_unfilter ( dc_bytes.data ( ), static_cast < int32_t > ( dc_count * 2 ), bytes );
		dc.resize ( static_cast < int32_t > ( dc_count ) );

		for ( int64_t i = 0; i < dc_count; i++ )
			dc [ i ] = static_cast < uint16_t > ( bytes [ i * 2 ] | ( bytes [ i * 2 + 1 ] << 8 ) );
	} else if ( dc_count ) {
		return false;
	}

	if ( runs_raw > 0 ) {
		if ( !zlib_unpack ( runs_at, runs_packed, packed_runs ) || packed_runs.count ( ) != runs_size )
			return false;

		if ( !exr_unpack_runs ( packed_runs.data ( ), static_cast < int32_t > ( runs_size ), runs, static_cast < int32_t > ( runs_raw ) ) )
			return false;
	}

	exr_dwa_coder coder;

	coder.ac = ac.data ( );
	coder.ac_end = ac.data ( ) + ac.count ( );
	coder.dc = dc.data ( );
	coder.dc_end = dc.data ( ) + dc.count ( );
	coder.to_linear = from.to_linear.data ( );

	for ( const exr_dwa_group& group : groups ) {
		if ( group.slots [ 0 ] < 0 || group.slots [ 1 ] < 0 || group.slots [ 2 ] < 0 )
			continue;

		for ( int32_t i = 0; i < 3; i++ )
			if ( schemes [ group.slots [ i ] ] != exr_dwa_dct )
				return false;

		if ( width > 0 && rows > 0 && !exr_dwa_decode ( coder, group.slots, 3, from, width, rows, true, planes ) )
			return false;

		for ( int32_t i = 0; i < 3; i++ )
			done [ group.slots [ i ] ] = true;
	}

	int64_t kept_used = 0;
	int64_t runs_used = 0;

	for ( int32_t c = 0; c < from.channels.count ( ); c++ ) {
		if ( done [ c ] || width < 1 || rows < 1 )
			continue;

		const exr_channel& channel = from.channels [ c ];
		int32_t size_of = channel.kind == 1 ? 2 : 4;
		int64_t pixels = static_cast < int64_t > ( width ) * rows;
		uint8_t* plane = planes [ c ].data ( );

		if ( schemes [ c ] == exr_dwa_dct ) {
			if ( !exr_dwa_decode ( coder, &c, 1, from, width, rows, !channel.linear, planes ) )
				return false;
		} else if ( schemes [ c ] == exr_dwa_runs ) {
			if ( runs_used + pixels * size_of > runs.count ( ) )
				return false;

			for ( int64_t p = 0; p < pixels; p++ )
				for ( int32_t b = 0; b < size_of; b++ )
					plane [ p * size_of + b ] = runs [ runs_used + b * pixels + p ];

			runs_used += pixels * size_of;
		} else {
			if ( kept_used + pixels * size_of > kept.count ( ) )
				return false;

			base::copy ( plane, kept.data ( ) + kept_used, static_cast < size_t > ( pixels * size_of ) );
			kept_used += pixels * size_of;
		}
	}

	int64_t row_bytes = 0;

	for ( const exr_channel& each : from.channels )
		row_bytes += static_cast < int64_t > ( width ) * ( each.kind == 1 ? 2 : 4 );

	out.resize ( static_cast < int32_t > ( row_bytes * rows ) );

	uint8_t* put = out.data ( );

	for ( int32_t y = 0; y < rows; y++ ) {
		for ( int32_t c = 0; c < from.channels.count ( ); c++ ) {
			int32_t size_of = from.channels [ c ].kind == 1 ? 2 : 4;

			base::copy ( put, planes [ c ].data ( ) + static_cast < int64_t > ( y ) * width * size_of, static_cast < size_t > ( width * size_of ) );
			put += width * size_of;
		}
	}

	return true;
}