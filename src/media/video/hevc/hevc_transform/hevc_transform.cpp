#include "media/video/hevc/hevc_transform/hevc_transform.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "base/math/math.h"

int32_t media::hevc_scale_factor ( const hevc_scaling& lists, int32_t log2, int32_t matrix, int32_t x, int32_t y ) {
	int32_t size = log2 - 2;

	if ( size == 0 )
		return lists.lists [ 0 ] [ matrix ] [ y * 4 + x ];

	if ( size == 1 )
		return lists.lists [ 1 ] [ matrix ] [ y * 8 + x ];

	if ( x == 0 && y == 0 )
		return lists.dc [ size ] [ matrix ];

	int32_t ratio = size - 1;

	return lists.lists [ size ] [ matrix ] [ ( y >> ratio ) * 8 + ( x >> ratio ) ];
}

void media::hevc_dequantize ( const hevc_decoder& decoder, const hevc_unit& unit, const hevc_block& block, int32_t qp, int32_t* levels ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	int32_t depth = block.component == 0 ? sps.depth : sps.chroma_depth;
	int32_t range = sps.extended_precision ? base::most ( 15, depth + 6 ) : 15;
	int32_t low = -( 1 << range );
	int32_t high = ( 1 << range ) - 1;
	int32_t size = 1 << block.log2;
	int32_t shift = depth + block.log2 + 10 - range;
	int64_t scale = static_cast < int64_t > ( hevc_level_scale [ qp % 6 ] ) << ( qp / 6 );
	bool flat = !sps.scaling_enabled || ( block.transform_skip && block.log2 > 2 );
	const hevc_scaling& lists = pps.scaling_present ? pps.scaling : sps.scaling;
	int32_t matrix = ( unit.intra ? 0 : 3 ) + block.component;

	for ( int32_t y = 0; y < size; y++ ) {
		for ( int32_t x = 0; x < size; x++ ) {
			int32_t& level = levels [ y * size + x ];

			if ( level == 0 )
				continue;

			int64_t factor = flat ? 16 : hevc_scale_factor ( lists, block.log2, matrix, x, y );
			int64_t value = ( static_cast < int64_t > ( level ) * factor * scale + ( static_cast < int64_t > ( 1 ) << ( shift - 1 ) ) ) >> shift;

			level = static_cast < int32_t > ( base::clamp < int64_t > ( value, low, high ) );
		}
	}
}

void media::hevc_inverse_line ( const int32_t* in, int32_t* out, int32_t size, bool dst ) {
	int32_t step = 32 / size;

	for ( int32_t n = 0; n < size; n++ ) {
		int64_t sum = 0;

		for ( int32_t k = 0; k < size; k++ ) {
			if ( in [ k ] == 0 )
				continue;

			int32_t weight = dst ? hevc_dst [ k ] [ n ] : hevc_transform_matrix [ k * step ] [ n ];

			sum += static_cast < int64_t > ( weight ) * in [ k ];
		}

		out [ n ] = static_cast < int32_t > ( sum );
	}
}

void media::hevc_inverse ( const hevc_decoder& decoder, const hevc_unit& unit, const hevc_block& block, int32_t* levels, int32_t* residual ) {
	const hevc_sps& sps = *decoder.sps;
	int32_t size = 1 << block.log2;
	int32_t count = size * size;
	int32_t depth = block.component == 0 ? sps.depth : sps.chroma_depth;
	bool rotate = sps.skip_rotation && size == 4 && unit.intra;

	if ( unit.bypass ) {
		for ( int32_t i = 0; i < count; i++ )
			residual [ i ] = rotate ? levels [ count - 1 - i ] : levels [ i ];

		return;
	}

	int32_t range = sps.extended_precision ? base::most ( 15, depth + 6 ) : 15;
	int32_t low = -( 1 << range );
	int32_t high = ( 1 << range ) - 1;
	int32_t shift = base::most ( 20 - depth, sps.extended_precision ? 11 : 0 );

	if ( block.transform_skip ) {
		int32_t ts_shift = ( sps.extended_precision ? base::least ( 5, shift - 2 ) : 5 ) + block.log2;

		for ( int32_t i = 0; i < count; i++ ) {
			int64_t value = static_cast < int64_t > ( rotate ? levels [ count - 1 - i ] : levels [ i ] ) << ts_shift;

			residual [ i ] = static_cast < int32_t > ( ( value + ( static_cast < int64_t > ( 1 ) << ( shift - 1 ) ) ) >> shift );
		}

		return;
	}

	bool dst = unit.intra && size == 4 && block.component == 0 && !( sps.implicit_rdpcm && unit.bypass );
	int32_t column [ 32 ] = { };
	int32_t line [ 32 ] = { };
	int32_t* middle = residual;

	for ( int32_t x = 0; x < size; x++ ) {
		bool any = false;

		for ( int32_t y = 0; y < size; y++ ) {
			column [ y ] = levels [ y * size + x ];
			any = any || column [ y ] != 0;
		}

		if ( !any ) {
			for ( int32_t y = 0; y < size; y++ )
				middle [ y * size + x ] = 0;

			continue;
		}

		hevc_inverse_line ( column, line, size, dst );

		for ( int32_t y = 0; y < size; y++ )
			middle [ y * size + x ] = base::clamp ( ( line [ y ] + 64 ) >> 7, low, high );
	}

	for ( int32_t y = 0; y < size; y++ ) {
		hevc_inverse_line ( middle + y * size, line, size, dst );

		for ( int32_t x = 0; x < size; x++ )
			residual [ y * size + x ] = ( line [ x ] + ( 1 << ( shift - 1 ) ) ) >> shift;
	}
}

void media::hevc_rdpcm ( int32_t* residual, int32_t size, bool vertical ) {
	if ( vertical ) {
		for ( int32_t y = 1; y < size; y++ )
			for ( int32_t x = 0; x < size; x++ )
				residual [ y * size + x ] += residual [ ( y - 1 ) * size + x ];
	} else {
		for ( int32_t y = 0; y < size; y++ )
			for ( int32_t x = 1; x < size; x++ )
				residual [ y * size + x ] += residual [ y * size + x - 1 ];
	}
}