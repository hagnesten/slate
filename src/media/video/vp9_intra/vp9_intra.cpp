#include "media/video/vp9_intra/vp9_intra.h"

void media::vp9_intra_edges ( const vp9_frame& frame, int32_t plane, int32_t x, int32_t y, int32_t size, int32_t mode, bool top, bool left, bool right, int32_t width, int32_t height, int32_t* above, int32_t* side ) {
	const uint16_t* pixels = frame.planes [ plane ].data ( );
	int32_t stride = frame.stride [ plane ];
	int32_t base = 128 << ( frame.depth - 8 );
	bool need_left = mode == 0 || mode == 2 || mode == 4 || mode == 5 || mode == 6 || mode == 7 || mode == 9;
	bool need_above = mode == 0 || mode == 1 || mode == 4 || mode == 5 || mode == 6 || mode == 9;
	bool need_right = mode == 3 || mode == 8;

	if ( need_left ) {
		if ( left ) {
			int32_t count = height - y < size ? height - y : size;

			for ( int32_t i = 0; i < size; i++ )
				side [ i ] = pixels [ ( y + ( i < count ? i : count - 1 ) ) * stride + x - 1 ];
		} else {
			for ( int32_t i = 0; i < size; i++ )
				side [ i ] = base + 1;
		}
	}

	if ( !need_above && !need_right )
		return;

	if ( !top ) {
		for ( int32_t i = -1; i < 2 * size; i++ )
			above [ i ] = base - 1;

		return;
	}

	const uint16_t* row = pixels + ( y - 1 ) * stride;
	int32_t wanted = need_right && size == 4 && right ? 2 * size : size;
	int32_t count = width - x < wanted ? width - x : wanted;

	for ( int32_t i = 0; i < 2 * size; i++ )
		above [ i ] = row [ x + ( i < count ? i : count - 1 ) ];

	above [ -1 ] = left ? row [ x - 1 ] : base + 1;
}

void media::vp9_intra_fill ( int32_t mode, int32_t size, bool top, bool left, const int32_t* above, const int32_t* side, int32_t depth, uint16_t* out, int32_t stride ) {
	int32_t top_value = ( 1 << depth ) - 1;
	int32_t value [ 32 * 32 ];

	if ( mode == 0 ) {
		int32_t sum = 0;
		int32_t count = 0;

		if ( top ) {
			for ( int32_t i = 0; i < size; i++ )
				sum += above [ i ];

			count += size;
		}

		if ( left ) {
			for ( int32_t i = 0; i < size; i++ )
				sum += side [ i ];

			count += size;
		}

		int32_t dc = count ? ( sum + ( count >> 1 ) ) / count : 128 << ( depth - 8 );

		for ( int32_t i = 0; i < size * size; i++ )
			value [ i ] = dc;
	} else if ( mode == 1 ) {
		for ( int32_t i = 0; i < size; i++ )
			for ( int32_t j = 0; j < size; j++ )
				value [ i * size + j ] = above [ j ];
	} else if ( mode == 2 ) {
		for ( int32_t i = 0; i < size; i++ )
			for ( int32_t j = 0; j < size; j++ )
				value [ i * size + j ] = side [ i ];
	} else if ( mode == 3 ) {
		for ( int32_t i = 0; i < size; i++ )
			for ( int32_t j = 0; j < size; j++ )
				value [ i * size + j ] = i + j + 2 < 2 * size ? ( above [ i + j ] + 2 * above [ i + j + 1 ] + above [ i + j + 2 ] + 2 ) >> 2 : above [ 2 * size - 1 ];
	} else if ( mode == 4 ) {
		value [ 0 ] = ( side [ 0 ] + 2 * above [ -1 ] + above [ 0 ] + 2 ) >> 2;

		for ( int32_t j = 1; j < size; j++ )
			value [ j ] = ( above [ j - 2 ] + 2 * above [ j - 1 ] + above [ j ] + 2 ) >> 2;

		value [ size ] = ( above [ -1 ] + 2 * side [ 0 ] + side [ 1 ] + 2 ) >> 2;

		for ( int32_t i = 2; i < size; i++ )
			value [ i * size ] = ( side [ i - 2 ] + 2 * side [ i - 1 ] + side [ i ] + 2 ) >> 2;

		for ( int32_t i = 1; i < size; i++ )
			for ( int32_t j = 1; j < size; j++ )
				value [ i * size + j ] = value [ ( i - 1 ) * size + j - 1 ];
	} else if ( mode == 5 ) {
		for ( int32_t j = 0; j < size; j++ )
			value [ j ] = ( above [ j - 1 ] + above [ j ] + 1 ) >> 1;

		value [ size ] = ( side [ 0 ] + 2 * above [ -1 ] + above [ 0 ] + 2 ) >> 2;

		for ( int32_t j = 1; j < size; j++ )
			value [ size + j ] = ( above [ j - 2 ] + 2 * above [ j - 1 ] + above [ j ] + 2 ) >> 2;

		value [ 2 * size ] = ( above [ -1 ] + 2 * side [ 0 ] + side [ 1 ] + 2 ) >> 2;

		for ( int32_t i = 3; i < size; i++ )
			value [ i * size ] = ( side [ i - 3 ] + 2 * side [ i - 2 ] + side [ i - 1 ] + 2 ) >> 2;

		for ( int32_t i = 2; i < size; i++ )
			for ( int32_t j = 1; j < size; j++ )
				value [ i * size + j ] = value [ ( i - 2 ) * size + j - 1 ];
	} else if ( mode == 6 ) {
		value [ 0 ] = ( side [ 0 ] + above [ -1 ] + 1 ) >> 1;

		for ( int32_t i = 1; i < size; i++ )
			value [ i * size ] = ( side [ i - 1 ] + side [ i ] + 1 ) >> 1;

		value [ 1 ] = ( side [ 0 ] + 2 * above [ -1 ] + above [ 0 ] + 2 ) >> 2;
		value [ size + 1 ] = ( above [ -1 ] + 2 * side [ 0 ] + side [ 1 ] + 2 ) >> 2;

		for ( int32_t i = 2; i < size; i++ )
			value [ i * size + 1 ] = ( side [ i - 2 ] + 2 * side [ i - 1 ] + side [ i ] + 2 ) >> 2;

		for ( int32_t j = 2; j < size; j++ )
			value [ j ] = ( above [ j - 3 ] + 2 * above [ j - 2 ] + above [ j - 1 ] + 2 ) >> 2;

		for ( int32_t i = 1; i < size; i++ )
			for ( int32_t j = 2; j < size; j++ )
				value [ i * size + j ] = value [ ( i - 1 ) * size + j - 2 ];
	} else if ( mode == 7 ) {
		for ( int32_t j = 0; j < size; j++ )
			value [ ( size - 1 ) * size + j ] = side [ size - 1 ];

		for ( int32_t i = 0; i < size - 1; i++ )
			value [ i * size ] = ( side [ i ] + side [ i + 1 ] + 1 ) >> 1;

		for ( int32_t i = 0; i < size - 2; i++ )
			value [ i * size + 1 ] = ( side [ i ] + 2 * side [ i + 1 ] + side [ i + 2 ] + 2 ) >> 2;

		value [ ( size - 2 ) * size + 1 ] = ( side [ size - 2 ] + 3 * side [ size - 1 ] + 2 ) >> 2;

		for ( int32_t j = 2; j < size; j++ )
			for ( int32_t i = size - 2; i >= 0; i-- )
				value [ i * size + j ] = value [ ( i + 1 ) * size + j - 2 ];
	} else if ( mode == 8 ) {
		for ( int32_t i = 0; i < size; i++ ) {
			for ( int32_t j = 0; j < size; j++ ) {
				int32_t at = ( i >> 1 ) + j;

				value [ i * size + j ] = ( i & 1 ) ? ( above [ at ] + 2 * above [ at + 1 ] + above [ at + 2 ] + 2 ) >> 2 : ( above [ at ] + above [ at + 1 ] + 1 ) >> 1;
			}
		}
	} else {
		for ( int32_t i = 0; i < size; i++ ) {
			for ( int32_t j = 0; j < size; j++ ) {
				int32_t pixel = side [ i ] + above [ j ] - above [ -1 ];

				value [ i * size + j ] = pixel < 0 ? 0 : pixel > top_value ? top_value : pixel;
			}
		}
	}

	for ( int32_t i = 0; i < size; i++ )
		for ( int32_t j = 0; j < size; j++ )
			out [ i * stride + j ] = static_cast < uint16_t > ( value [ i * size + j ] );
}

void media::vp9_intra_predict ( vp9_frame& frame, int32_t plane, int32_t x, int32_t y, int32_t tx, int32_t mode, bool top, bool left, bool right, int32_t width, int32_t height ) {
	int32_t size = 4 << tx;
	int32_t above_data [ 65 ] = { };
	int32_t side [ 32 ] = { };

	vp9_intra_edges ( frame, plane, x, y, size, mode, top, left, right, width, height, above_data + 1, side );
	vp9_intra_fill ( mode, size, top, left, above_data + 1, side, frame.depth, frame.planes [ plane ].data ( ) + y * frame.stride [ plane ] + x, frame.stride [ plane ] );
}