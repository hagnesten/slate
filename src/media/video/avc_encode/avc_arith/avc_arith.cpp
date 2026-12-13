#include "media/video/avc_encode/avc_arith/avc_arith.h"
#include "media/video/avc/avc_cabac/avc_cabac.h"
#include "media/video/avc/avc_tables/avc_tables.h"
#include "base/math/math.h"

void media::avc_arith_start ( avc_arith& engine, base::bits_out& out, int32_t kind, int32_t init, int32_t qp ) {
	engine.out = &out;
	engine.low = 0;
	engine.range = 510;
	engine.outstanding = 0;
	engine.first = true;
	avc_cabac_contexts ( engine.model, kind, init, qp );
}

void media::avc_arith_bit ( avc_arith& engine, uint32_t bit ) {
	if ( engine.first )
		engine.first = false;
	else
		base::bits_put ( *engine.out, bit, 1 );

	for ( ; engine.outstanding > 0; engine.outstanding-- )
		base::bits_put ( *engine.out, 1 - bit, 1 );
}

void media::avc_arith_renorm ( avc_arith& engine ) {
	while ( engine.range < 256 ) {
		if ( engine.low < 256 ) {
			avc_arith_bit ( engine, 0 );
		} else if ( engine.low >= 512 ) {
			engine.low -= 512;
			avc_arith_bit ( engine, 1 );
		} else {
			engine.low -= 256;
			engine.outstanding++;
		}

		engine.range <<= 1;
		engine.low <<= 1;
	}
}

void media::avc_put_decision ( avc_arith& engine, int32_t context, uint32_t bin ) {
	uint8_t& slot = engine.model.states [ context ];
	uint32_t state = slot >> 1;
	uint32_t most = slot & 1;
	uint32_t lps = avc_range_lps [ state ] [ ( engine.range >> 6 ) & 3 ];

	engine.range -= lps;

	if ( bin != most ) {
		engine.low += engine.range;
		engine.range = lps;

		if ( state == 0 )
			most ^= 1;

		state = avc_next_lps [ state ];
	} else {
		state = avc_next_mps [ state ];
	}

	slot = static_cast < uint8_t > ( state << 1 | most );
	avc_arith_renorm ( engine );
}

void media::avc_put_bypass ( avc_arith& engine, uint32_t bin ) {
	engine.low <<= 1;

	if ( bin )
		engine.low += engine.range;

	if ( engine.low >= 1024 ) {
		avc_arith_bit ( engine, 1 );
		engine.low -= 1024;
	} else if ( engine.low < 512 ) {
		avc_arith_bit ( engine, 0 );
	} else {
		engine.low -= 512;
		engine.outstanding++;
	}
}

void media::avc_put_terminate ( avc_arith& engine, uint32_t bin ) {
	engine.range -= 2;

	if ( !bin ) {
		avc_arith_renorm ( engine );

		return;
	}

	engine.low += engine.range;
	engine.range = 2;
	avc_arith_renorm ( engine );
	avc_arith_bit ( engine, engine.low >> 9 & 1 );
	base::bits_put ( *engine.out, ( ( engine.low >> 7 ) & 3 ) | 1, 2 );
}

void media::avc_put_golomb ( avc_arith& engine, uint32_t value, int32_t k ) {
	while ( value >= ( 1u << k ) ) {
		avc_put_bypass ( engine, 1 );
		value -= 1u << k;
		k++;
	}

	avc_put_bypass ( engine, 0 );

	while ( k-- > 0 )
		avc_put_bypass ( engine, value >> k & 1 );
}

void media::avc_put_intra_type ( avc_arith& engine, int32_t offset, int32_t increment, int32_t type ) {
	bool prefix = offset == 3;

	avc_put_decision ( engine, offset + ( prefix ? increment : 0 ), type != 0 ? 1 : 0 );

	if ( type == 0 )
		return;

	avc_put_terminate ( engine, type == 25 ? 1 : 0 );

	if ( type == 25 )
		return;

	int32_t value = type - 1;
	int32_t luma = value / 12;
	int32_t chroma = ( value / 4 ) % 3;
	int32_t mode = value % 4;

	avc_put_decision ( engine, offset + ( prefix ? 3 : 1 ), luma );
	avc_put_decision ( engine, offset + ( prefix ? 4 : 2 ), chroma != 0 ? 1 : 0 );

	if ( chroma != 0 )
		avc_put_decision ( engine, offset + ( prefix ? 5 : 2 ), chroma == 2 ? 1 : 0 );

	avc_put_decision ( engine, offset + ( prefix ? 6 : 3 ), mode >> 1 );
	avc_put_decision ( engine, offset + ( prefix ? 7 : 3 ), mode & 1 );
}

void media::avc_put_p_type ( avc_arith& engine, int32_t type ) {
	if ( type >= 5 ) {
		avc_put_decision ( engine, 14, 1 );
		avc_put_intra_type ( engine, 17, 0, type - 5 );

		return;
	}

	avc_put_decision ( engine, 14, 0 );

	if ( type == 0 || type == 3 ) {
		avc_put_decision ( engine, 15, 0 );
		avc_put_decision ( engine, 16, type == 3 ? 1 : 0 );

		return;
	}

	avc_put_decision ( engine, 15, 1 );
	avc_put_decision ( engine, 17, type == 1 ? 1 : 0 );
}

void media::avc_put_b_type ( avc_arith& engine, int32_t increment, int32_t type ) {
	avc_put_decision ( engine, 27 + increment, type == 0 ? 0 : 1 );

	if ( type == 0 )
		return;

	if ( type == 1 || type == 2 ) {
		avc_put_decision ( engine, 30, 0 );
		avc_put_decision ( engine, 32, type == 2 ? 1 : 0 );

		return;
	}

	avc_put_decision ( engine, 30, 1 );

	int32_t bits = type >= 23 ? 13 : type - 3;

	avc_put_decision ( engine, 31, static_cast < uint32_t > ( bits >> 3 & 1 ) );
	avc_put_decision ( engine, 32, static_cast < uint32_t > ( bits >> 2 & 1 ) );
	avc_put_decision ( engine, 32, static_cast < uint32_t > ( bits >> 1 & 1 ) );
	avc_put_decision ( engine, 32, static_cast < uint32_t > ( bits & 1 ) );

	if ( type >= 23 )
		avc_put_intra_type ( engine, 32, 0, type - 23 );
}

void media::avc_put_p_sub ( avc_arith& engine, int32_t sub ) {
	avc_put_decision ( engine, 21, sub == 0 ? 1 : 0 );

	if ( sub == 0 )
		return;

	avc_put_decision ( engine, 22, sub == 1 ? 0 : 1 );

	if ( sub != 1 )
		avc_put_decision ( engine, 23, sub == 2 ? 1 : 0 );
}

void media::avc_put_reference ( avc_arith& engine, int32_t increment, int32_t value ) {
	avc_put_decision ( engine, 54 + increment, value > 0 ? 1 : 0 );

	if ( value == 0 )
		return;

	avc_put_decision ( engine, 58, value > 1 ? 1 : 0 );

	for ( int32_t i = 2; i < value; i++ )
		avc_put_decision ( engine, 59, 1 );

	if ( value > 1 )
		avc_put_decision ( engine, 59, 0 );
}

void media::avc_put_difference ( avc_arith& engine, int32_t offset, int32_t sum, int32_t value ) {
	int32_t increment = sum < 3 ? 0 : sum > 32 ? 2 : 1;
	int32_t magnitude = value < 0 ? -value : value;

	avc_put_decision ( engine, offset + increment, magnitude != 0 ? 1 : 0 );

	if ( magnitude == 0 )
		return;

	for ( int32_t prefix = 1; prefix < 9; prefix++ ) {
		bool more = magnitude > prefix;

		avc_put_decision ( engine, offset + ( prefix < 4 ? prefix + 2 : 6 ), more ? 1 : 0 );

		if ( !more )
			break;
	}

	if ( magnitude >= 9 )
		avc_put_golomb ( engine, static_cast < uint32_t > ( magnitude - 9 ), 3 );

	avc_put_bypass ( engine, value < 0 ? 1 : 0 );
}

void media::avc_put_qp_delta ( avc_arith& engine, int32_t increment, int32_t delta ) {
	int32_t count = delta > 0 ? 2 * delta - 1 : -2 * delta;

	avc_put_decision ( engine, 60 + increment, count != 0 ? 1 : 0 );

	if ( count == 0 )
		return;

	for ( int32_t i = 1; i < count; i++ )
		avc_put_decision ( engine, 60 + ( i == 1 ? 2 : 3 ), 1 );

	avc_put_decision ( engine, 60 + ( count == 1 ? 2 : 3 ), 0 );
}

void media::avc_put_chroma_mode ( avc_arith& engine, int32_t increment, int32_t mode ) {
	avc_put_decision ( engine, 64 + increment, mode != 0 ? 1 : 0 );

	if ( mode == 0 )
		return;

	avc_put_decision ( engine, 67, mode != 1 ? 1 : 0 );

	if ( mode != 1 )
		avc_put_decision ( engine, 67, mode == 3 ? 1 : 0 );
}

void media::avc_put_intra_mode ( avc_arith& engine, int32_t remaining ) {
	avc_put_decision ( engine, 68, remaining < 0 ? 1 : 0 );

	if ( remaining < 0 )
		return;

	for ( int32_t b = 0; b < 3; b++ )
		avc_put_decision ( engine, 69, remaining >> b & 1 );
}

bool media::avc_put_residual ( avc_arith& engine, int32_t category, int32_t flag_increment, int32_t chroma_count, int32_t start, int32_t end, const int32_t* levels ) {
	int32_t sig_base = avc_significant_offsets [ 0 ] [ category ];
	int32_t last_base = avc_last_offsets [ 0 ] [ category ];
	int32_t level_base = avc_level_offsets [ category ];
	bool wide = category == 5;
	int32_t last = -1;

	for ( int32_t i = start; i <= end; i++ )
		if ( levels [ i ] != 0 )
			last = i;

	if ( flag_increment >= 0 )
		avc_put_decision ( engine, avc_cbf_offsets [ category ] + flag_increment, last >= 0 ? 1 : 0 );

	if ( last < 0 )
		return false;

	for ( int32_t i = start; i < end; i++ ) {
		int32_t increment = category == 3 ? base::least ( i / chroma_count, 2 ) : wide ? avc_significance8 [ 0 ] [ i ] : i;
		bool significant = levels [ i ] != 0;

		avc_put_decision ( engine, sig_base + increment, significant ? 1 : 0 );

		if ( !significant )
			continue;

		avc_put_decision ( engine, last_base + ( wide ? avc_last8 [ i ] : increment ), i == last ? 1 : 0 );

		if ( i == last )
			break;
	}

	int32_t ones = 0;
	int32_t greater = 0;

	for ( int32_t i = last; i >= start; i-- ) {
		if ( levels [ i ] == 0 )
			continue;

		int32_t magnitude = levels [ i ] < 0 ? -levels [ i ] : levels [ i ];
		int32_t value = magnitude - 1;

		avc_put_decision ( engine, level_base + ( greater != 0 ? 0 : base::least ( 4, 1 + ones ) ), value > 0 ? 1 : 0 );

		if ( value > 0 ) {
			int32_t context = level_base + 5 + base::least ( 4 - ( category == 3 ? 1 : 0 ), greater );

			for ( int32_t k = 1; k < 14; k++ ) {
				bool more = value > k;

				avc_put_decision ( engine, context, more ? 1 : 0 );

				if ( !more )
					break;
			}

			if ( value >= 14 )
				avc_put_golomb ( engine, static_cast < uint32_t > ( value - 14 ), 0 );
		}

		if ( magnitude == 1 )
			ones++;
		else
			greater++;

		avc_put_bypass ( engine, levels [ i ] < 0 ? 1 : 0 );
	}

	return true;
}