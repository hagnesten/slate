#include "media/video/vp9_tokens/vp9_tokens.h"
#include "media/video/vp9_tables/vp9_tables.h"
#include "media/video/vp9_lookup/vp9_lookup.h"

void media::vp9_scan_for ( int32_t tx, int32_t type, const int16_t*& scan, const int16_t*& neighbors ) {
	bool row = type == 1;
	bool column = type == 2;

	if ( tx == 0 ) {
		scan = row ? vp9_row_scan_4 : column ? vp9_col_scan_4 : vp9_default_scan_4;
		neighbors = row ? vp9_row_neighbors_4 : column ? vp9_col_neighbors_4 : vp9_default_neighbors_4;
	} else if ( tx == 1 ) {
		scan = row ? vp9_row_scan_8 : column ? vp9_col_scan_8 : vp9_default_scan_8;
		neighbors = row ? vp9_row_neighbors_8 : column ? vp9_col_neighbors_8 : vp9_default_neighbors_8;
	} else if ( tx == 2 ) {
		scan = row ? vp9_row_scan_16 : column ? vp9_col_scan_16 : vp9_default_scan_16;
		neighbors = row ? vp9_row_neighbors_16 : column ? vp9_col_neighbors_16 : vp9_default_neighbors_16;
	} else {
		scan = vp9_default_scan_32;
		neighbors = vp9_default_neighbors_32;
	}
}

int32_t media::vp9_read_coefficients ( vp9_decoder& into, vp9_lane& lane, int32_t plane, int32_t tx, int32_t type, bool inter, int32_t segment, int32_t context, int32_t* out ) {
	const int16_t* scan = nullptr;
	const int16_t* neighbors = nullptr;
	int32_t limit = 16 << ( tx << 1 );
	int32_t kind = plane > 0 ? 1 : 0;
	int32_t reference = inter ? 1 : 0;
	const int16_t* dequant = plane > 0 ? into.uv_dequant [ segment ] : into.y_dequant [ segment ];
	int32_t shift = tx == 3 ? 1 : 0;
	int32_t cat6_bits = into.depth == 12 ? 18 : into.depth == 10 ? 16 : 14;
	const uint8_t* cat6 = vp9_cat6_probs + ( 18 - cat6_bits );
	uint8_t* cache = lane.token_cache;
	vp8_bools& bools = lane.bools;
	int32_t factor = dequant [ 0 ];
	int32_t c = 0;

	vp9_scan_for ( tx, type, scan, neighbors );

	while ( c < limit ) {
		int32_t band = tx == 0 ? vp9_band_4x4 [ c ] : vp9_band_8x8_plus [ c ];
		const uint8_t* probs = into.probs.coef [ tx ] [ kind ] [ reference ] [ band ] [ context ];

		lane.counts.eob [ tx ] [ kind ] [ reference ] [ band ] [ context ]++;

		if ( !vp8_bool ( bools, probs [ 0 ] ) ) {
			lane.counts.coef [ tx ] [ kind ] [ reference ] [ band ] [ context ] [ 3 ]++;

			break;
		}

		bool finished = false;

		while ( !vp8_bool ( bools, probs [ 1 ] ) ) {
			lane.counts.coef [ tx ] [ kind ] [ reference ] [ band ] [ context ] [ 0 ]++;
			factor = dequant [ 1 ];
			cache [ scan [ c ] ] = 0;
			c++;

			if ( c >= limit ) {
				finished = true;

				break;
			}

			context = ( 1 + cache [ neighbors [ 2 * c ] ] + cache [ neighbors [ 2 * c + 1 ] ] ) >> 1;
			band = tx == 0 ? vp9_band_4x4 [ c ] : vp9_band_8x8_plus [ c ];
			probs = into.probs.coef [ tx ] [ kind ] [ reference ] [ band ] [ context ];
		}

		if ( finished )
			return c;

		int64_t value = 0;

		if ( !vp8_bool ( bools, probs [ 2 ] ) ) {
			lane.counts.coef [ tx ] [ kind ] [ reference ] [ band ] [ context ] [ 1 ]++;
			cache [ scan [ c ] ] = 1;
			value = factor >> shift;
		} else {
			const uint8_t* pareto = vp9_pareto [ probs [ 2 ] - 1 ];

			lane.counts.coef [ tx ] [ kind ] [ reference ] [ band ] [ context ] [ 2 ]++;

			if ( !vp8_bool ( bools, pareto [ 0 ] ) ) {
				if ( !vp8_bool ( bools, pareto [ 1 ] ) ) {
					cache [ scan [ c ] ] = 2;
					value = ( 2 * factor ) >> shift;
				} else {
					cache [ scan [ c ] ] = 3;
					value = ( ( 3 + vp8_bool ( bools, pareto [ 2 ] ) ) * factor ) >> shift;
				}
			} else {
				int32_t token = 0;

				if ( !vp8_bool ( bools, pareto [ 3 ] ) ) {
					cache [ scan [ c ] ] = 4;
					token = vp8_bool ( bools, pareto [ 4 ] ) ? 1 : 0;
				} else {
					cache [ scan [ c ] ] = 5;

					if ( !vp8_bool ( bools, pareto [ 5 ] ) )
						token = vp8_bool ( bools, pareto [ 6 ] ) ? 3 : 2;
					else
						token = vp8_bool ( bools, pareto [ 7 ] ) ? 5 : 4;
				}

				const uint8_t* extra = token == 5 ? cat6 : vp9_cat_probs [ token ];
				int32_t count = token == 5 ? cat6_bits : token + 1;
				int32_t bits = 0;

				for ( int32_t i = 0; i < count; i++ )
					bits = ( bits << 1 ) | vp8_bool ( bools, extra [ i ] );

				value = ( static_cast < int64_t > ( vp9_cat_minimum [ token ] + bits ) * factor ) >> shift;
			}
		}

		out [ scan [ c ] ] = static_cast < int32_t > ( vp8_bool ( bools, 128 ) ? -value : value );
		c++;

		if ( c < limit )
			context = ( 1 + cache [ neighbors [ 2 * c ] ] + cache [ neighbors [ 2 * c + 1 ] ] ) >> 1;

		factor = dequant [ 1 ];
	}

	return c;
}

int32_t media::vp9_read_tokens ( vp9_decoder& into, vp9_lane& lane, int32_t plane, int32_t x, int32_t y, int32_t tx, int32_t type, bool inter, int32_t segment, int32_t wide, int32_t high ) {
	uint8_t* above = into.above_nonzero [ plane ].data ( ) + x;
	uint8_t* left = lane.left_nonzero [ plane ] + y;
	int32_t span = 1 << tx;
	int32_t context = 0;
	bool above_set = false;
	bool left_set = false;

	for ( int32_t i = 0; i < span; i++ ) {
		above_set = above_set || above [ i ] != 0;
		left_set = left_set || left [ i ] != 0;
	}

	context = ( above_set ? 1 : 0 ) + ( left_set ? 1 : 0 );

	int32_t eob = vp9_read_coefficients ( into, lane, plane, tx, type, inter, segment, context, lane.coefficients );

	for ( int32_t i = 0; i < span; i++ ) {
		above [ i ] = static_cast < uint8_t > ( eob > 0 && i < wide ? 1 : 0 );
		left [ i ] = static_cast < uint8_t > ( eob > 0 && i < high ? 1 : 0 );
	}

	return eob;
}