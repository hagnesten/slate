#include "media/video/av1/av1_superres/av1_superres.h"
#include "media/video/av1/av1_tables/av1_tables.h"
#include "base/math/math.h"

void media::av1_superres_row ( const uint16_t* in, uint16_t* out, int32_t in_width, int32_t out_width, int32_t limit, int32_t depth ) {
	int32_t step = ( ( in_width << 14 ) + out_width / 2 ) / out_width;
	int32_t error = out_width * step - ( in_width << 14 );
	int32_t start = ( -( ( out_width - in_width ) << 13 ) + out_width / 2 ) / out_width + 128 - error / 2;
	int32_t high = ( 1 << depth ) - 1;

	start = static_cast < int32_t > ( static_cast < uint32_t > ( start ) & ( ( 1u << 14 ) - 1 ) );

	int32_t position = start;

	for ( int32_t x = 0; x < out_width; x++ ) {
		int32_t pixel = position >> 14;
		const int16_t* filter = av1_upscale_filter [ ( position & ( ( 1 << 14 ) - 1 ) ) >> 8 ];
		int32_t sum = 0;

		for ( int32_t k = 0; k < 8; k++ )
			sum += in [ base::clamp ( pixel + k - 4, 0, limit - 1 ) ] * filter [ k ];

		out [ x ] = static_cast < uint16_t > ( base::clamp ( ( sum + 64 ) >> 7, 0, high ) );
		position += step;
	}
}

void media::av1_superres_frame ( av1_decoder& decoder, av1_frame& frame ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	int32_t planes = sequence.mono ? 1 : 3;
	base::list < uint16_t > row;

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		int32_t sx = plane ? sequence.sub_x : 0;
		int32_t sy = plane ? sequence.sub_y : 0;
		int32_t in_width = ( header.width + sx ) >> sx;
		int32_t out_width = ( header.upscaled_width + sx ) >> sx;
		int32_t limit = ( header.mi_cols * 4 ) >> sx;
		int32_t rows = ( header.height + sy ) >> sy;
		int32_t stride = frame.stride [ plane ];
		uint16_t* pixels = frame.planes [ plane ].data ( );

		row.resize ( limit );

		for ( int32_t y = 0; y < rows; y++ ) {
			for ( int32_t x = 0; x < limit; x++ )
				row [ x ] = pixels [ y * stride + x ];

			av1_superres_row ( row.data ( ), pixels + y * stride, in_width, out_width, limit, sequence.depth );
		}

		frame.plane_width [ plane ] = out_width;
	}
}