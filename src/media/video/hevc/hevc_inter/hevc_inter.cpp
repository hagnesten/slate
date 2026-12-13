#include "media/video/hevc/hevc_inter/hevc_inter.h"
#include "media/video/hevc/hevc_tables/hevc_tables.h"
#include "base/math/math.h"

void media::hevc_interpolate ( const hevc_picture& reference, int32_t c, int32_t x, int32_t y, int32_t width, int32_t height, int32_t mvx, int32_t mvy, int32_t* out ) {
	int32_t depth = c ? reference.chroma_depth : reference.depth;
	int32_t plane_width = c ? reference.chroma_width : reference.width;
	int32_t plane_height = c ? reference.chroma_height : reference.height;
	int32_t stride = reference.stride [ c ];
	const uint16_t* plane = reference.planes [ c ].data ( );
	int32_t taps = c ? 4 : 8;
	int32_t half = c ? 1 : 3;
	int32_t bits = c ? 3 : 2;
	int32_t mask = ( 1 << bits ) - 1;
	int32_t fx = mvx & mask;
	int32_t fy = mvy & mask;
	int32_t ix = x + ( mvx >> bits );
	int32_t iy = y + ( mvy >> bits );
	int32_t shift1 = base::least ( 4, depth - 8 );
	int32_t shift3 = base::most ( 2, 14 - depth );
	const int32_t* wx = c ? hevc_epel_filters [ fx ] : hevc_qpel_filters [ fx ];
	const int32_t* wy = c ? hevc_epel_filters [ fy ] : hevc_qpel_filters [ fy ];
	int32_t columns [ 64 + 8 ] = { };

	for ( int32_t i = 0; i < width + taps; i++ )
		columns [ i ] = base::clamp ( ix + i - half, 0, plane_width - 1 );

	if ( fx == 0 && fy == 0 ) {
		for ( int32_t j = 0; j < height; j++ ) {
			const uint16_t* row = plane + base::clamp ( iy + j, 0, plane_height - 1 ) * stride;

			for ( int32_t i = 0; i < width; i++ )
				out [ j * width + i ] = row [ columns [ i + half ] ] << shift3;
		}

		return;
	}

	if ( fy == 0 ) {
		for ( int32_t j = 0; j < height; j++ ) {
			const uint16_t* row = plane + base::clamp ( iy + j, 0, plane_height - 1 ) * stride;

			for ( int32_t i = 0; i < width; i++ ) {
				int32_t sum = 0;

				for ( int32_t k = 0; k < taps; k++ )
					sum += wx [ k ] * row [ columns [ i + k ] ];

				out [ j * width + i ] = sum >> shift1;
			}
		}

		return;
	}

	if ( fx == 0 ) {
		for ( int32_t j = 0; j < height; j++ ) {
			for ( int32_t i = 0; i < width; i++ ) {
				int32_t sum = 0;

				for ( int32_t k = 0; k < taps; k++ )
					sum += wy [ k ] * plane [ base::clamp ( iy + j + k - half, 0, plane_height - 1 ) * stride + columns [ i + half ] ];

				out [ j * width + i ] = sum >> shift1;
			}
		}

		return;
	}

	int32_t temp [ ( 64 + 8 ) * 64 ] = { };
	int32_t rows = height + taps - 1;

	for ( int32_t r = 0; r < rows; r++ ) {
		const uint16_t* row = plane + base::clamp ( iy + r - half, 0, plane_height - 1 ) * stride;

		for ( int32_t i = 0; i < width; i++ ) {
			int32_t sum = 0;

			for ( int32_t k = 0; k < taps; k++ )
				sum += wx [ k ] * row [ columns [ i + k ] ];

			temp [ r * width + i ] = sum >> shift1;
		}
	}

	for ( int32_t j = 0; j < height; j++ ) {
		for ( int32_t i = 0; i < width; i++ ) {
			int32_t sum = 0;

			for ( int32_t k = 0; k < taps; k++ )
				sum += wy [ k ] * temp [ ( j + k ) * width + i ];

			out [ j * width + i ] = sum >> 6;
		}
	}
}

void media::hevc_weigh ( hevc_decoder& decoder, int32_t c, int32_t x, int32_t y, int32_t width, int32_t height, const hevc_motion& motion ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	const hevc_slice& slice = decoder.slice;
	hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t depth = c ? sps.chroma_depth : sps.depth;
	int32_t high = ( 1 << depth ) - 1;
	int32_t stride = picture.stride [ c ];
	uint16_t* out = picture.planes [ c ].data ( ) + y * stride + x;
	bool both = motion.ref [ 0 ] >= 0 && motion.ref [ 1 ] >= 0;
	int32_t single = motion.ref [ 0 ] >= 0 ? 0 : 1;
	bool weighted = ( slice.type == hevc_slice_p && pps.weighted ) || ( slice.type == hevc_slice_b && pps.weighted_bi );
	const int32_t* p0 = decoder.prediction [ 0 ];
	const int32_t* p1 = decoder.prediction [ 1 ];
	int32_t shift = 14 - depth;

	if ( !weighted ) {
		if ( both ) {
			int32_t bi = shift + 1;
			int32_t round = 1 << ( bi - 1 );

			for ( int32_t j = 0; j < height; j++ )
				for ( int32_t i = 0; i < width; i++ )
					out [ j * stride + i ] = static_cast < uint16_t > ( base::clamp ( ( p0 [ j * width + i ] + p1 [ j * width + i ] + round ) >> bi, 0, high ) );
		} else {
			const int32_t* p = decoder.prediction [ single ];
			int32_t round = shift > 0 ? 1 << ( shift - 1 ) : 0;

			for ( int32_t j = 0; j < height; j++ )
				for ( int32_t i = 0; i < width; i++ )
					out [ j * stride + i ] = static_cast < uint16_t > ( base::clamp ( ( p [ j * width + i ] + round ) >> shift, 0, high ) );
		}

		return;
	}

	const hevc_weights& weights = slice.weights;
	int32_t log2 = ( c ? weights.chroma_log2 : weights.luma_log2 ) + shift;
	int32_t offset_shift = sps.high_offsets ? 0 : depth - 8;
	int32_t w [ 2 ] = { };
	int32_t o [ 2 ] = { };

	for ( int32_t list = 0; list < 2; list++ ) {
		int32_t ref = motion.ref [ list ];

		if ( ref < 0 )
			continue;

		w [ list ] = c ? weights.chroma_weight [ list ] [ ref ] [ c - 1 ] : weights.luma_weight [ list ] [ ref ];
		o [ list ] = ( c ? weights.chroma_offset [ list ] [ ref ] [ c - 1 ] : weights.luma_offset [ list ] [ ref ] ) * ( 1 << offset_shift );
	}

	if ( both ) {
		for ( int32_t j = 0; j < height; j++ )
			for ( int32_t i = 0; i < width; i++ )
				out [ j * stride + i ] = static_cast < uint16_t > ( base::clamp ( ( p0 [ j * width + i ] * w [ 0 ] + p1 [ j * width + i ] * w [ 1 ] + ( ( o [ 0 ] + o [ 1 ] + 1 ) << log2 ) ) >> ( log2 + 1 ), 0, high ) );

		return;
	}

	const int32_t* p = decoder.prediction [ single ];

	for ( int32_t j = 0; j < height; j++ ) {
		for ( int32_t i = 0; i < width; i++ ) {
			int32_t value = log2 >= 1 ? ( ( p [ j * width + i ] * w [ single ] + ( 1 << ( log2 - 1 ) ) ) >> log2 ) + o [ single ] : p [ j * width + i ] * w [ single ] + o [ single ];

			out [ j * stride + i ] = static_cast < uint16_t > ( base::clamp ( value, 0, high ) );
		}
	}
}

void media::hevc_inter_predict ( hevc_decoder& decoder, int32_t x, int32_t y, int32_t width, int32_t height, const hevc_motion& motion ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_slice& slice = decoder.slice;
	int32_t components = sps.chroma_array != 0 ? 3 : 1;

	for ( int32_t c = 0; c < components; c++ ) {
		int32_t sx = c ? sps.sub_x : 0;
		int32_t sy = c ? sps.sub_y : 0;
		int32_t cx = x >> sx;
		int32_t cy = y >> sy;
		int32_t cw = width >> sx;
		int32_t ch = height >> sy;

		for ( int32_t list = 0; list < 2; list++ ) {
			if ( motion.ref [ list ] < 0 )
				continue;

			const hevc_picture& reference = decoder.pool [ slice.list [ list ] [ motion.ref [ list ] ] ];
			int32_t mvx = motion.mv [ list ] [ 0 ];
			int32_t mvy = motion.mv [ list ] [ 1 ];

			if ( c ) {
				mvx = mvx * 2 / ( 1 << sps.sub_x );
				mvy = mvy * 2 / ( 1 << sps.sub_y );
			}

			hevc_interpolate ( reference, c, cx, cy, cw, ch, mvx, mvy, decoder.prediction [ list ] );
		}

		hevc_weigh ( decoder, c, cx, cy, cw, ch, motion );
	}
}