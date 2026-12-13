#include "media/video/hevc/hevc_sao/hevc_sao.h"
#include "media/video/hevc/hevc_intra/hevc_intra.h"
#include "base/math/math.h"

bool media::hevc_sao_reachable ( const hevc_decoder& decoder, int32_t x, int32_t y, int32_t nx, int32_t ny ) {
	const hevc_sps& sps = *decoder.sps;
	const hevc_pps& pps = *decoder.pps;
	int32_t here = ( y >> sps.log2_ctb ) * sps.ctb_cols + ( x >> sps.log2_ctb );
	int32_t near = ( ny >> sps.log2_ctb ) * sps.ctb_cols + ( nx >> sps.log2_ctb );

	if ( here == near )
		return true;

	if ( decoder.ctb_slice_rs [ here ] != decoder.ctb_slice_rs [ near ] ) {
		int32_t zs_here = decoder.min_tb_zs [ ( y >> sps.log2_min_tb ) * decoder.min_tb_cols + ( x >> sps.log2_min_tb ) ];
		int32_t zs_near = decoder.min_tb_zs [ ( ny >> sps.log2_min_tb ) * decoder.min_tb_cols + ( nx >> sps.log2_min_tb ) ];
		int32_t slice_here = base::clamp ( decoder.ctb_slice [ here ], 0, decoder.filters.count ( ) - 1 );
		int32_t slice_near = base::clamp ( decoder.ctb_slice [ near ], 0, decoder.filters.count ( ) - 1 );

		if ( zs_near < zs_here && !decoder.filters [ slice_here ].across )
			return false;

		if ( zs_here < zs_near && !decoder.filters [ slice_near ].across )
			return false;
	}

	if ( !pps.filter_across_tiles && decoder.tile_id [ decoder.rs_to_ts [ here ] ] != decoder.tile_id [ decoder.rs_to_ts [ near ] ] )
		return false;

	return true;
}

void media::hevc_sao_block ( hevc_decoder& decoder, int32_t c, int32_t rx, int32_t ry, const hevc_sao& params ) {
	const hevc_sps& sps = *decoder.sps;
	hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t type = params.type [ c ];

	if ( type == 0 )
		return;

	int32_t sx = c ? sps.sub_x : 0;
	int32_t sy = c ? sps.sub_y : 0;
	int32_t plane_width = c ? picture.chroma_width : picture.width;
	int32_t plane_height = c ? picture.chroma_height : picture.height;
	int32_t size_x = ( 1 << sps.log2_ctb ) >> sx;
	int32_t size_y = ( 1 << sps.log2_ctb ) >> sy;
	int32_t x0 = rx * size_x;
	int32_t y0 = ry * size_y;
	int32_t x1 = base::least ( x0 + size_x, plane_width );
	int32_t y1 = base::least ( y0 + size_y, plane_height );
	int32_t stride = picture.stride [ c ];
	const uint16_t* source = decoder.scratch [ c ].data ( );
	uint16_t* out = picture.planes [ c ].data ( );
	int32_t depth = c ? sps.chroma_depth : sps.depth;
	int32_t high = ( 1 << depth ) - 1;
	const int32_t* offsets = params.offsets [ c ];
	int32_t bands [ 32 ] = { };

	if ( type == 1 )
		for ( int32_t k = 0; k < 4; k++ )
			bands [ ( k + params.band [ c ] ) & 31 ] = k + 1;

	int32_t band_shift = depth - 5;
	int32_t eo = params.eo_class [ c ];

	for ( int32_t y = y0; y < y1; y++ ) {
		for ( int32_t x = x0; x < x1; x++ ) {
			int32_t lx = x << sx;
			int32_t ly = y << sy;

			if ( hevc_cell_at ( decoder, lx, ly ).flags & hevc_cell_unfiltered )
				continue;

			int32_t value = source [ y * stride + x ];

			if ( type == 1 ) {
				int32_t band = bands [ value >> band_shift ];

				if ( band )
					out [ y * stride + x ] = static_cast < uint16_t > ( base::clamp ( value + offsets [ band - 1 ], 0, high ) );

				continue;
			}

			bool usable = true;
			int32_t neighbors [ 2 ] = { };

			for ( int32_t k = 0; k < 2 && usable; k++ ) {
				int32_t nx = x + hevc_sao_steps [ eo ] [ k ] [ 0 ];
				int32_t ny = y + hevc_sao_steps [ eo ] [ k ] [ 1 ];

				if ( nx < 0 || ny < 0 || nx >= plane_width || ny >= plane_height ) {
					usable = false;

					break;
				}

				if ( ( nx < x0 || ny < y0 || nx >= x0 + size_x || ny >= y0 + size_y ) && !hevc_sao_reachable ( decoder, lx, ly, nx << sx, ny << sy ) ) {
					usable = false;

					break;
				}

				neighbors [ k ] = source [ ny * stride + nx ];
			}

			if ( !usable )
				continue;

			int32_t edge = 2 + ( value > neighbors [ 0 ] ? 1 : value < neighbors [ 0 ] ? -1 : 0 ) + ( value > neighbors [ 1 ] ? 1 : value < neighbors [ 1 ] ? -1 : 0 );

			if ( edge == 2 )
				continue;

			int32_t index = edge < 2 ? edge + 1 : edge;

			out [ y * stride + x ] = static_cast < uint16_t > ( base::clamp ( value + offsets [ index - 1 ], 0, high ) );
		}
	}
}

void media::hevc_apply_sao ( hevc_decoder& decoder ) {
	const hevc_sps& sps = *decoder.sps;
	hevc_picture& picture = decoder.pool [ decoder.current ];
	int32_t components = sps.chroma_array != 0 ? 3 : 1;
	bool any = false;

	for ( const hevc_sao& params : decoder.sao )
		if ( params.type [ 0 ] || params.type [ 1 ] || params.type [ 2 ] )
			any = true;

	if ( !any )
		return;

	for ( int32_t c = 0; c < components; c++ )
		decoder.scratch [ c ] = picture.planes [ c ];

	for ( int32_t ry = 0; ry < sps.ctb_rows; ry++ )
		for ( int32_t rx = 0; rx < sps.ctb_cols; rx++ )
			for ( int32_t c = 0; c < components; c++ )
				hevc_sao_block ( decoder, c, rx, ry, decoder.sao [ ry * sps.ctb_cols + rx ] );
}