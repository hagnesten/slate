#include "media/video/hevc/hevc_intra/hevc_intra.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "base/math/math.h"

bool media::hevc_available ( const hevc_decoder& decoder, int32_t x, int32_t y, int32_t nx, int32_t ny ) {
	const hevc_sps& sps = *decoder.sps;

	if ( nx < 0 || ny < 0 || nx >= sps.width || ny >= sps.height )
		return false;

	int32_t near = decoder.min_tb_zs [ ( ny >> sps.log2_min_tb ) * decoder.min_tb_cols + ( nx >> sps.log2_min_tb ) ];
	int32_t here = decoder.min_tb_zs [ ( y >> sps.log2_min_tb ) * decoder.min_tb_cols + ( x >> sps.log2_min_tb ) ];

	if ( near > here )
		return false;

	int32_t near_ctb = ( ny >> sps.log2_ctb ) * sps.ctb_cols + ( nx >> sps.log2_ctb );
	int32_t here_ctb = ( y >> sps.log2_ctb ) * sps.ctb_cols + ( x >> sps.log2_ctb );

	if ( decoder.ctb_slice_rs [ near_ctb ] != decoder.ctb_slice_rs [ here_ctb ] || decoder.ctb_slice_rs [ near_ctb ] < 0 )
		return false;

	return decoder.tile_id [ decoder.rs_to_ts [ near_ctb ] ] == decoder.tile_id [ decoder.rs_to_ts [ here_ctb ] ];
}

media::hevc_cell& media::hevc_cell_at ( hevc_decoder& decoder, int32_t x, int32_t y ) {
	return decoder.cells [ ( y >> 2 ) * decoder.cell_cols + ( x >> 2 ) ];
}

const media::hevc_cell& media::hevc_cell_at ( const hevc_decoder& decoder, int32_t x, int32_t y ) {
	return decoder.cells [ ( y >> 2 ) * decoder.cell_cols + ( x >> 2 ) ];
}

void media::hevc_gather_references ( hevc_decoder& decoder, int32_t c, int32_t x, int32_t y, int32_t size, int32_t* references ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	const hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t sx = c ? sps.sub_x : 0;
	int32_t sy = c ? sps.sub_y : 0;
	int32_t stride = picture.stride [ c ];
	const uint16_t* plane = picture.planes [ c ].data ( );
	int32_t x_luma = x << sx;
	int32_t y_luma = y << sy;
	int32_t total = 4 * size + 1;
	bool present [ 129 ] = { };
	int32_t found = 0;

	for ( int32_t i = 0; i < total; i++ ) {
		int32_t nx = 0;
		int32_t ny = 0;

		if ( i < 2 * size ) {
			nx = x - 1;
			ny = y + 2 * size - 1 - i;
		} else if ( i == 2 * size ) {
			nx = x - 1;
			ny = y - 1;
		} else {
			nx = x + i - 2 * size - 1;
			ny = y - 1;
		}

		int32_t lx = nx << sx;
		int32_t ly = ny << sy;
		bool usable = hevc_available ( decoder, x_luma, y_luma, lx, ly );

		if ( usable && pps.constrained_intra && !( hevc_cell_at ( decoder, lx, ly ).flags & hevc_cell_intra ) )
			usable = false;

		if ( usable ) {
			references [ i ] = plane [ ny * stride + nx ];
			present [ i ] = true;
			found++;
		}
	}

	if ( found == 0 ) {
		int32_t gray = 1 << ( ( c ? sps.chroma_depth : sps.depth ) - 1 );

		for ( int32_t i = 0; i < total; i++ )
			references [ i ] = gray;

		return;
	}

	if ( !present [ 0 ] ) {
		for ( int32_t i = 1; i < total; i++ ) {
			if ( present [ i ] ) {
				references [ 0 ] = references [ i ];

				break;
			}
		}
	}

	for ( int32_t i = 1; i < total; i++ )
		if ( !present [ i ] )
			references [ i ] = references [ i - 1 ];
}

void media::hevc_filter_references ( const hevc_decoder& decoder, int32_t c, int32_t size, int32_t mode, int32_t* references ) {
	const hevc_sps& sps = *decoder.sps;

	if ( sps.smoothing_off || mode == 1 || size == 4 )
		return;

	if ( c != 0 && sps.chroma_array != 3 )
		return;

	int32_t distance = base::least ( mode > 26 ? mode - 26 : 26 - mode, mode > 10 ? mode - 10 : 10 - mode );
	int32_t threshold = size == 8 ? 7 : size == 16 ? 1 : 0;

	if ( distance <= threshold )
		return;

	int32_t total = 4 * size + 1;
	int32_t corner = 2 * size;
	int32_t filtered [ 129 ] = { };

	if ( sps.strong_smoothing && c == 0 && size == 32 ) {
		int32_t limit = 1 << ( sps.depth - 5 );
		int32_t bottom = references [ 0 ];
		int32_t left_mid = references [ corner - size ];
		int32_t top_mid = references [ corner + size ];
		int32_t right = references [ total - 1 ];
		int32_t middle = references [ corner ];
		int32_t top_flat = middle + right - 2 * top_mid;
		int32_t left_flat = middle + bottom - 2 * left_mid;

		if ( ( top_flat < 0 ? -top_flat : top_flat ) < limit && ( left_flat < 0 ? -left_flat : left_flat ) < limit ) {
			for ( int32_t k = 0; k < 63; k++ ) {
				filtered [ corner - 1 - k ] = ( ( 63 - k ) * middle + ( k + 1 ) * bottom + 32 ) >> 6;
				filtered [ corner + 1 + k ] = ( ( 63 - k ) * middle + ( k + 1 ) * right + 32 ) >> 6;
			}

			filtered [ 0 ] = bottom;
			filtered [ corner ] = middle;
			filtered [ total - 1 ] = right;

			for ( int32_t i = 0; i < total; i++ )
				references [ i ] = filtered [ i ];

			return;
		}
	}

	filtered [ 0 ] = references [ 0 ];
	filtered [ total - 1 ] = references [ total - 1 ];

	for ( int32_t i = 1; i < total - 1; i++ )
		filtered [ i ] = ( references [ i - 1 ] + 2 * references [ i ] + references [ i + 1 ] + 2 ) >> 2;

	for ( int32_t i = 0; i < total; i++ )
		references [ i ] = filtered [ i ];
}

void media::hevc_predict_intra ( hevc_decoder& decoder, const hevc_unit& unit, int32_t c, int32_t x, int32_t y, int32_t log2, int32_t mode ) {
	const hevc_sps& sps = *decoder.sps;
	hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t size = 1 << log2;
	int32_t references [ 129 ] = { };
	int32_t depth = c ? sps.chroma_depth : sps.depth;
	int32_t high = ( 1 << depth ) - 1;
	int32_t stride = picture.stride [ c ];
	uint16_t* out = picture.planes [ c ].data ( ) + y * stride + x;
	int32_t corner = 2 * size;
	bool edges = c == 0 && size < 32 && !( sps.implicit_rdpcm && unit.bypass );

	hevc_gather_references ( decoder, c, x, y, size, references );
	hevc_filter_references ( decoder, c, size, mode, references );

	int32_t* left = references + corner;
	int32_t* top = references + corner;

	if ( mode == 0 ) {
		for ( int32_t j = 0; j < size; j++ )
			for ( int32_t i = 0; i < size; i++ )
				out [ j * stride + i ] = static_cast < uint16_t > ( ( ( size - 1 - i ) * left [ -1 - j ] + ( i + 1 ) * top [ 1 + size ] + ( size - 1 - j ) * top [ 1 + i ] + ( j + 1 ) * left [ -1 - size ] + size ) >> ( log2 + 1 ) );

		return;
	}

	if ( mode == 1 ) {
		int32_t sum = size;

		for ( int32_t i = 0; i < size; i++ )
			sum += top [ 1 + i ] + left [ -1 - i ];

		int32_t dc = sum >> ( log2 + 1 );

		for ( int32_t j = 0; j < size; j++ )
			for ( int32_t i = 0; i < size; i++ )
				out [ j * stride + i ] = static_cast < uint16_t > ( dc );

		if ( edges ) {
			out [ 0 ] = static_cast < uint16_t > ( ( left [ -1 ] + 2 * dc + top [ 1 ] + 2 ) >> 2 );

			for ( int32_t i = 1; i < size; i++ )
				out [ i ] = static_cast < uint16_t > ( ( top [ 1 + i ] + 3 * dc + 2 ) >> 2 );

			for ( int32_t j = 1; j < size; j++ )
				out [ j * stride ] = static_cast < uint16_t > ( ( left [ -1 - j ] + 3 * dc + 2 ) >> 2 );
		}

		return;
	}

	int32_t angle = hevc_intra_angles [ mode - 2 ];
	int32_t line [ 3 * 32 + 2 ] = { };
	int32_t* reference = line + size;
	bool vertical = mode >= 18;

	for ( int32_t k = 0; k <= size; k++ )
		reference [ k ] = vertical ? top [ k ] : left [ -k ];

	if ( angle < 0 ) {
		int32_t inverse = hevc_inverse_angles [ mode - 11 ];

		if ( ( ( size * angle ) >> 5 ) < -1 )
			for ( int32_t k = ( size * angle ) >> 5; k <= -1; k++ ) {
				int32_t pick = ( k * inverse + 128 ) >> 8;

				reference [ k ] = vertical ? left [ -pick ] : top [ pick ];
			}
	} else {
		for ( int32_t k = size + 1; k <= 2 * size; k++ )
			reference [ k ] = vertical ? top [ k ] : left [ -k ];
	}

	for ( int32_t j = 0; j < size; j++ ) {
		for ( int32_t i = 0; i < size; i++ ) {
			int32_t along = vertical ? j : i;
			int32_t across = vertical ? i : j;
			int32_t index = ( ( along + 1 ) * angle ) >> 5;
			int32_t fraction = ( ( along + 1 ) * angle ) & 31;
			int32_t value = fraction ? ( ( 32 - fraction ) * reference [ across + index + 1 ] + fraction * reference [ across + index + 2 ] + 16 ) >> 5 : reference [ across + index + 1 ];

			out [ j * stride + i ] = static_cast < uint16_t > ( value );
		}
	}

	if ( edges && mode == 26 )
		for ( int32_t j = 0; j < size; j++ )
			out [ j * stride ] = static_cast < uint16_t > ( base::clamp ( top [ 1 ] + ( ( left [ -1 - j ] - left [ 0 ] ) >> 1 ), 0, high ) );

	if ( edges && mode == 10 )
		for ( int32_t i = 0; i < size; i++ )
			out [ i ] = static_cast < uint16_t > ( base::clamp ( left [ -1 ] + ( ( top [ 1 + i ] - top [ 0 ] ) >> 1 ), 0, high ) );
}