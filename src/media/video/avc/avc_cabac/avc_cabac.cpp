#include "media/video/avc/avc_cabac/avc_cabac.h"
#include "media/video/avc/avc_tables/avc_tables.h"
#include "base/math/math.h"

const uint8_t media::avc_significance8 [ 2 ] [ 63 ] = {
	{
		0, 1, 2, 3, 4, 5, 5, 4, 4, 3, 3, 4, 4, 4, 5, 5, 4, 4, 4, 4, 3, 3, 6, 7, 7, 7, 8, 9, 10, 9, 8, 7,
		7, 6, 11, 12, 13, 11, 6, 7, 8, 9, 14, 10, 9, 8, 6, 11, 12, 13, 11, 6, 9, 14, 10, 9, 11, 12, 13, 11, 14, 10, 12
	},
	{
		0, 1, 1, 2, 2, 3, 3, 4, 5, 6, 7, 7, 7, 8, 4, 5, 6, 9, 10, 10, 8, 11, 12, 11, 9, 9, 10, 10, 8, 11, 12, 11,
		9, 9, 10, 10, 8, 11, 12, 11, 9, 9, 10, 10, 8, 13, 13, 9, 9, 10, 10, 8, 13, 13, 9, 9, 10, 10, 14, 14, 14, 14, 14
	}
};

const uint8_t media::avc_last8 [ 63 ] = {
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
	3, 3, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8
};

const uint16_t media::avc_cbf_offsets [ 14 ] = { 85, 89, 93, 97, 101, 1012, 460, 464, 468, 1016, 472, 476, 480, 1020 };

const uint16_t media::avc_significant_offsets [ 2 ] [ 14 ] = {
	{ 105, 120, 134, 149, 152, 402, 484, 499, 513, 660, 528, 543, 557, 718 },
	{ 277, 292, 306, 321, 324, 436, 776, 791, 805, 675, 820, 835, 849, 733 }
};

const uint16_t media::avc_last_offsets [ 2 ] [ 14 ] = {
	{ 166, 181, 195, 210, 213, 417, 572, 587, 601, 690, 616, 631, 645, 748 },
	{ 338, 353, 367, 382, 385, 451, 864, 879, 893, 699, 908, 923, 937, 757 }
};

const uint16_t media::avc_level_offsets [ 14 ] = { 227, 237, 247, 257, 266, 426, 952, 962, 972, 708, 982, 992, 1002, 766 };

uint32_t media::avc_cabac_bit ( avc_cabac& engine ) {
	int64_t byte = engine.at >> 3;
	uint32_t bit = byte < engine.size ? engine.data [ byte ] >> ( 7 - ( engine.at & 7 ) ) & 1 : 0;

	engine.at++;

	return bit;
}

void media::avc_cabac_start ( avc_cabac& engine, const uint8_t* data, int64_t size, int64_t at ) {
	engine.data = data;
	engine.size = size;
	engine.at = at;
	engine.range = 510;
	engine.offset = 0;

	for ( int32_t i = 0; i < 9; i++ )
		engine.offset = engine.offset << 1 | avc_cabac_bit ( engine );
}

void media::avc_cabac_contexts ( avc_cabac& engine, int32_t kind, int32_t init, int32_t qp ) {
	int32_t table = kind == 2 ? 0 : init + 1;
	int32_t clipped = base::clamp ( qp, 0, 51 );

	for ( int32_t i = 0; i < 1024; i++ ) {
		int32_t m = avc_cabac_init [ table ] [ i ] [ 0 ];
		int32_t n = avc_cabac_init [ table ] [ i ] [ 1 ];
		int32_t state = base::clamp ( ( ( m * clipped ) >> 4 ) + n, 1, 126 );

		engine.states [ i ] = static_cast < uint8_t > ( state <= 63 ? ( 63 - state ) << 1 : ( ( state - 64 ) << 1 ) | 1 );
	}

	engine.states [ 276 ] = 63 << 1;
}

uint32_t media::avc_decision ( avc_cabac& engine, int32_t context ) {
	uint8_t& slot = engine.states [ context ];
	uint32_t state = slot >> 1;
	uint32_t most = slot & 1;
	uint32_t lps = avc_range_lps [ state ] [ ( engine.range >> 6 ) & 3 ];
	uint32_t bin = 0;

	engine.range -= lps;

	if ( engine.offset >= engine.range ) {
		bin = most ^ 1;
		engine.offset -= engine.range;
		engine.range = lps;

		if ( state == 0 )
			most ^= 1;

		state = avc_next_lps [ state ];
	} else {
		bin = most;
		state = avc_next_mps [ state ];
	}

	slot = static_cast < uint8_t > ( state << 1 | most );

	while ( engine.range < 256 ) {
		engine.range <<= 1;
		engine.offset = engine.offset << 1 | avc_cabac_bit ( engine );
	}

	return bin;
}

uint32_t media::avc_bypass ( avc_cabac& engine ) {
	engine.offset = engine.offset << 1 | avc_cabac_bit ( engine );

	if ( engine.offset >= engine.range ) {
		engine.offset -= engine.range;

		return 1;
	}

	return 0;
}

uint32_t media::avc_terminate ( avc_cabac& engine ) {
	engine.range -= 2;

	if ( engine.offset >= engine.range )
		return 1;

	while ( engine.range < 256 ) {
		engine.range <<= 1;
		engine.offset = engine.offset << 1 | avc_cabac_bit ( engine );
	}

	return 0;
}

int32_t media::avc_cabac_intra_type ( avc_cabac& engine, int32_t offset, int32_t increment ) {
	bool prefix = offset == 3;

	if ( !avc_decision ( engine, offset + ( prefix ? increment : 0 ) ) )
		return 0;

	if ( avc_terminate ( engine ) )
		return 25;

	int32_t luma = static_cast < int32_t > ( avc_decision ( engine, offset + ( prefix ? 3 : 1 ) ) );
	int32_t chroma = static_cast < int32_t > ( avc_decision ( engine, offset + ( prefix ? 4 : 2 ) ) );

	if ( chroma )
		chroma += static_cast < int32_t > ( avc_decision ( engine, offset + ( prefix ? 5 : 2 ) ) );

	int32_t mode = static_cast < int32_t > ( avc_decision ( engine, offset + ( prefix ? 6 : 3 ) ) ) << 1;

	mode |= static_cast < int32_t > ( avc_decision ( engine, offset + ( prefix ? 7 : 3 ) ) );

	return 1 + mode + 4 * chroma + 12 * luma;
}

int32_t media::avc_cabac_p_type ( avc_cabac& engine ) {
	if ( avc_decision ( engine, 14 ) )
		return 5 + avc_cabac_intra_type ( engine, 17, 0 );

	if ( !avc_decision ( engine, 15 ) )
		return avc_decision ( engine, 16 ) ? 3 : 0;

	return avc_decision ( engine, 17 ) ? 1 : 2;
}

int32_t media::avc_cabac_b_type ( avc_cabac& engine, int32_t increment ) {
	if ( !avc_decision ( engine, 27 + increment ) )
		return 0;

	if ( !avc_decision ( engine, 30 ) )
		return 1 + static_cast < int32_t > ( avc_decision ( engine, 32 ) );

	int32_t bits = static_cast < int32_t > ( avc_decision ( engine, 31 ) ) << 3;

	bits |= static_cast < int32_t > ( avc_decision ( engine, 32 ) ) << 2;
	bits |= static_cast < int32_t > ( avc_decision ( engine, 32 ) ) << 1;
	bits |= static_cast < int32_t > ( avc_decision ( engine, 32 ) );

	if ( bits < 8 )
		return bits + 3;

	if ( bits == 13 )
		return 23 + avc_cabac_intra_type ( engine, 32, 0 );

	if ( bits == 14 )
		return 11;

	if ( bits == 15 )
		return 22;

	bits = bits << 1 | static_cast < int32_t > ( avc_decision ( engine, 32 ) );

	return bits - 4;
}

int32_t media::avc_cabac_p_sub ( avc_cabac& engine ) {
	if ( avc_decision ( engine, 21 ) )
		return 0;

	if ( !avc_decision ( engine, 22 ) )
		return 1;

	return avc_decision ( engine, 23 ) ? 2 : 3;
}

int32_t media::avc_cabac_b_sub ( avc_cabac& engine ) {
	if ( !avc_decision ( engine, 36 ) )
		return 0;

	if ( !avc_decision ( engine, 37 ) )
		return 1 + static_cast < int32_t > ( avc_decision ( engine, 39 ) );

	int32_t kind = 3;

	if ( avc_decision ( engine, 38 ) ) {
		if ( avc_decision ( engine, 39 ) )
			return 11 + static_cast < int32_t > ( avc_decision ( engine, 39 ) );

		kind += 4;
	}

	kind += 2 * static_cast < int32_t > ( avc_decision ( engine, 39 ) );
	kind += static_cast < int32_t > ( avc_decision ( engine, 39 ) );

	return kind;
}

int32_t media::avc_cabac_reference ( avc_cabac& engine, int32_t increment ) {
	int32_t value = 0;

	if ( !avc_decision ( engine, 54 + increment ) )
		return 0;

	value = 1;

	if ( !avc_decision ( engine, 58 ) )
		return value;

	value = 2;

	while ( value < 64 && avc_decision ( engine, 59 ) )
		value++;

	return value;
}

int32_t media::avc_cabac_difference ( avc_cabac& engine, int32_t offset, int32_t sum ) {
	int32_t increment = sum < 3 ? 0 : sum > 32 ? 2 : 1;
	int32_t prefix = 0;

	if ( !avc_decision ( engine, offset + increment ) )
		return 0;

	prefix = 1;

	while ( prefix < 9 && avc_decision ( engine, offset + ( prefix < 4 ? prefix + 2 : 6 ) ) )
		prefix++;

	int32_t value = prefix;

	if ( prefix >= 9 ) {
		int32_t k = 3;

		while ( avc_bypass ( engine ) && k < 30 ) {
			value += 1 << k;
			k++;
		}

		while ( k-- > 0 )
			value += static_cast < int32_t > ( avc_bypass ( engine ) ) << k;
	}

	return avc_bypass ( engine ) ? -value : value;
}

int32_t media::avc_cabac_qp_delta ( avc_cabac& engine, int32_t increment ) {
	int32_t count = 0;

	if ( !avc_decision ( engine, 60 + increment ) )
		return 0;

	count = 1;

	while ( count < 104 && avc_decision ( engine, 60 + ( count == 1 ? 2 : 3 ) ) )
		count++;

	return count & 1 ? ( count + 1 ) / 2 : -( count / 2 );
}

int32_t media::avc_cabac_chroma_mode ( avc_cabac& engine, int32_t increment ) {
	if ( !avc_decision ( engine, 64 + increment ) )
		return 0;

	if ( !avc_decision ( engine, 67 ) )
		return 1;

	return avc_decision ( engine, 67 ) ? 3 : 2;
}

int32_t media::avc_cabac_intra_mode ( avc_cabac& engine ) {
	if ( avc_decision ( engine, 68 ) )
		return -1;

	int32_t mode = static_cast < int32_t > ( avc_decision ( engine, 69 ) );

	mode |= static_cast < int32_t > ( avc_decision ( engine, 69 ) ) << 1;
	mode |= static_cast < int32_t > ( avc_decision ( engine, 69 ) ) << 2;

	return mode;
}

bool media::avc_cabac_residual ( avc_cabac& engine, int32_t category, int32_t flag_increment, bool field, int32_t chroma_count, int32_t start, int32_t end, int32_t count, int32_t* levels ) {
	bool significant [ 64 ] = { };
	int32_t frame = field ? 1 : 0;
	int32_t sig_base = avc_significant_offsets [ frame ] [ category ];
	int32_t last_base = avc_last_offsets [ frame ] [ category ];
	int32_t level_base = avc_level_offsets [ category ];
	bool wide = category == 5 || category == 9 || category == 13;

	for ( int32_t i = 0; i < count; i++ )
		levels [ i ] = 0;

	if ( flag_increment >= 0 && !avc_decision ( engine, avc_cbf_offsets [ category ] + flag_increment ) )
		return false;

	int32_t total = end + 1;

	for ( int32_t i = start; i < total - 1; i++ ) {
		int32_t increment = category == 3 ? base::least ( i / chroma_count, 2 ) : wide ? avc_significance8 [ frame ] [ i ] : i;

		significant [ i ] = avc_decision ( engine, sig_base + increment ) != 0;

		if ( significant [ i ] && avc_decision ( engine, last_base + ( category == 3 ? base::least ( i / chroma_count, 2 ) : wide ? avc_last8 [ i ] : i ) ) )
			total = i + 1;
	}

	significant [ total - 1 ] = true;

	int32_t ones = 0;
	int32_t greater = 0;

	for ( int32_t i = total - 1; i >= start; i-- ) {
		if ( !significant [ i ] )
			continue;

		int32_t value = 0;

		if ( avc_decision ( engine, level_base + ( greater != 0 ? 0 : base::least ( 4, 1 + ones ) ) ) ) {
			int32_t context = level_base + 5 + base::least ( 4 - ( category == 3 ? 1 : 0 ), greater );

			value = 1;

			while ( value < 14 && avc_decision ( engine, context ) )
				value++;

			if ( value >= 14 ) {
				int32_t k = 0;

				while ( avc_bypass ( engine ) && k < 30 ) {
					value += 1 << k;
					k++;
				}

				while ( k-- > 0 )
					value += static_cast < int32_t > ( avc_bypass ( engine ) ) << k;
			}
		}

		int32_t magnitude = value + 1;

		if ( magnitude == 1 )
			ones++;
		else
			greater++;

		levels [ i ] = avc_bypass ( engine ) ? -magnitude : magnitude;
	}

	return true;
}