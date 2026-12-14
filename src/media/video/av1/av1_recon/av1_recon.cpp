#include "media/video/av1/av1_recon/av1_recon.h"
#include "media/video/av1/av1_ipred/av1_ipred.h"
#include "media/video/av1/av1_inter/av1_inter.h"
#include "media/video/av1/av1_itx/av1_itx.h"
#include "media/video/av1/av1_coef/av1_coef.h"
#include "media/video/av1/av1_lookup/av1_lookup.h"
#include "media/video/av1/av1_modes/av1_modes.h"
#include "base/math/math.h"

uint8_t& media::av1_decoded_at ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t row, int32_t col ) {
	return lane.block_decoded [ plane ] [ row + 1 ] [ col + 1 ];
}

void media::av1_clear_decoded ( av1_decoder& decoder, av1_lane& lane, int32_t row, int32_t col, int32_t size4 ) {
	const av1_sequence& sequence = decoder.sequence;
	int32_t planes = sequence.mono ? 1 : 3;

	for ( int32_t plane = 0; plane < planes; plane++ ) {
		int32_t sx = plane ? sequence.sub_x : 0;
		int32_t sy = plane ? sequence.sub_y : 0;
		int32_t width4 = ( lane.tile_col_end - col ) >> sx;
		int32_t height4 = ( lane.tile_row_end - row ) >> sy;

		for ( int32_t y = -1; y <= ( size4 >> sy ); y++ ) {
			for ( int32_t x = -1; x <= ( size4 >> sx ); x++ ) {
				uint8_t value = 0;

				if ( y < 0 && x < width4 )
					value = 1;
				else if ( x < 0 && y < height4 )
					value = 1;

				av1_decoded_at ( decoder, lane, plane, y, x ) = value;
			}
		}

		av1_decoded_at ( decoder, lane, plane, size4 >> sy, -1 ) = 0;
	}
}

int32_t media::av1_plane_tx_size ( const av1_decoder& decoder, const av1_lane& lane, int32_t plane, int32_t size ) {
	if ( plane == 0 )
		return size;

	int32_t plane_size = av1_subsampled [ lane.block.size ] [ decoder.sequence.sub_x ] [ decoder.sequence.sub_y ];
	int32_t tx = av1_max_tx_rect [ plane_size ];

	if ( av1_tx_wide [ tx ] == 64 || av1_tx_high [ tx ] == 64 ) {
		if ( tx == 17 )
			return 9;

		if ( tx == 18 )
			return 10;

		return 3;
	}

	return tx;
}

int32_t media::av1_find_tx_size ( int32_t w, int32_t h ) {
	for ( int32_t size = 0; size < 19; size++ )
		if ( av1_tx_wide [ size ] == w && av1_tx_high [ size ] == h )
			return size;

	return 0;
}

void media::av1_reconstruct ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t x, int32_t y, int32_t size ) {
	av1_frame& frame = decoder.pool [ decoder.current ];
	int32_t stride = frame.stride [ plane ];
	uint16_t* out = frame.planes [ plane ].data ( ) + y * stride + x;
	int32_t w = av1_tx_wide [ size ];
	int32_t h = av1_tx_high [ size ];
	int32_t high = ( 1 << decoder.sequence.depth ) - 1;

	av1_inverse_transform ( lane.coefficients, lane.residual, size, lane.tx_type, decoder.sequence.depth, lane.block.lossless );

	for ( int32_t i = 0; i < h; i++ )
		for ( int32_t j = 0; j < w; j++ )
			out [ i * stride + j ] = static_cast < uint16_t > ( base::clamp ( out [ i * stride + j ] + lane.residual [ i * w + j ], 0, high ) );
}

void media::av1_transform_block ( av1_decoder& decoder, av1_lane& lane, int32_t plane, int32_t base_x, int32_t base_y, int32_t size, int32_t x, int32_t y ) {
	const av1_header& header = decoder.header;
	const av1_sequence& sequence = decoder.sequence;
	av1_block& b = lane.block;
	int32_t start_x = base_x + 4 * x;
	int32_t start_y = base_y + 4 * y;
	int32_t sx = plane ? sequence.sub_x : 0;
	int32_t sy = plane ? sequence.sub_y : 0;
	int32_t row = ( start_y << sy ) >> 2;
	int32_t col = ( start_x << sx ) >> 2;
	int32_t mask = sequence.use_128 ? 31 : 15;
	int32_t sub_row = row & mask;
	int32_t sub_col = col & mask;
	int32_t step_x = av1_tx_wide [ size ] >> 2;
	int32_t step_y = av1_tx_high [ size ] >> 2;
	int32_t max_x = ( header.mi_cols * 4 ) >> sx;
	int32_t max_y = ( header.mi_rows * 4 ) >> sy;

	if ( start_x >= max_x || start_y >= max_y )
		return;

	if ( !b.is_inter ) {
		if ( ( plane == 0 && b.palette_y ) || ( plane != 0 && b.palette_uv ) ) {
			av1_predict_palette ( decoder, lane, plane, start_x, start_y, x, y, size );
		} else {
			bool cfl = plane > 0 && b.uv_mode == av1_cfl_pred;
			int32_t mode = plane == 0 ? b.y_mode : cfl ? av1_dc_pred : b.uv_mode;
			bool have_left = ( plane == 0 ? b.avail_l : b.avail_l_chroma ) || x > 0;
			bool have_above = ( plane == 0 ? b.avail_u : b.avail_u_chroma ) || y > 0;
			bool above_right = av1_decoded_at ( decoder, lane, plane, ( sub_row >> sy ) - 1, ( sub_col >> sx ) + step_x ) != 0;
			bool below_left = av1_decoded_at ( decoder, lane, plane, ( sub_row >> sy ) + step_y, ( sub_col >> sx ) - 1 ) != 0;

			av1_predict_intra ( decoder, lane, plane, start_x, start_y, have_left, have_above, above_right, below_left, mode, av1_tx_wide_log2 [ size ], av1_tx_high_log2 [ size ] );

			if ( cfl )
				av1_predict_cfl ( decoder, lane, plane, start_x, start_y, size );
		}

		if ( plane == 0 ) {
			lane.max_luma_w = start_x + step_x * 4;
			lane.max_luma_h = start_y + step_y * 4;
		}
	}

	if ( !b.skip ) {
		int32_t eob = av1_coeffs ( decoder, lane, plane, start_x >> 2, start_y >> 2, size, start_x >> 2, start_y >> 2 );

		if ( lane.corrupt )
			return;

		if ( eob > 0 )
			av1_reconstruct ( decoder, lane, plane, start_x, start_y, size );
	}

	int32_t lf_stride = decoder.lf_stride [ plane ];

	for ( int32_t i = 0; i < step_y; i++ ) {
		for ( int32_t j = 0; j < step_x; j++ ) {
			int32_t r = ( row >> sy ) + i;
			int32_t c = ( col >> sx ) + j;

			if ( c < lf_stride && r * lf_stride + c < decoder.lf_tx_sizes [ plane ].count ( ) )
				decoder.lf_tx_sizes [ plane ] [ r * lf_stride + c ] = static_cast < uint8_t > ( size );

			av1_decoded_at ( decoder, lane, plane, ( sub_row >> sy ) + i, ( sub_col >> sx ) + j ) = 1;
		}
	}
}

void media::av1_transform_tree ( av1_decoder& decoder, av1_lane& lane, int32_t start_x, int32_t start_y, int32_t w, int32_t h ) {
	const av1_header& header = decoder.header;

	if ( start_x >= header.mi_cols * 4 || start_y >= header.mi_rows * 4 )
		return;

	int32_t luma = av1_mi_at ( decoder, start_y >> 2, start_x >> 2 ).inter_tx;
	int32_t luma_w = av1_tx_wide [ luma ];
	int32_t luma_h = av1_tx_high [ luma ];

	if ( w <= luma_w && h <= luma_h ) {
		av1_transform_block ( decoder, lane, 0, start_x, start_y, av1_find_tx_size ( w, h ), 0, 0 );

		return;
	}

	if ( w > h ) {
		av1_transform_tree ( decoder, lane, start_x, start_y, w / 2, h );
		av1_transform_tree ( decoder, lane, start_x + w / 2, start_y, w / 2, h );
	} else if ( w < h ) {
		av1_transform_tree ( decoder, lane, start_x, start_y, w, h / 2 );
		av1_transform_tree ( decoder, lane, start_x, start_y + h / 2, w, h / 2 );
	} else {
		av1_transform_tree ( decoder, lane, start_x, start_y, w / 2, h / 2 );
		av1_transform_tree ( decoder, lane, start_x + w / 2, start_y, w / 2, h / 2 );
		av1_transform_tree ( decoder, lane, start_x, start_y + h / 2, w / 2, h / 2 );
		av1_transform_tree ( decoder, lane, start_x + w / 2, start_y + h / 2, w / 2, h / 2 );
	}
}

void media::av1_compute_prediction ( av1_decoder& decoder, av1_lane& lane ) {
	if ( lane.block.is_inter )
		av1_inter_prediction ( decoder, lane );
}

void media::av1_residual ( av1_decoder& decoder, av1_lane& lane ) {
	const av1_sequence& sequence = decoder.sequence;
	av1_block& b = lane.block;
	int32_t width_chunks = base::most ( 1, b.w4 >> 4 );
	int32_t height_chunks = base::most ( 1, b.h4 >> 4 );
	int32_t chunk_size = width_chunks > 1 || height_chunks > 1 ? av1_block_64x64 : b.size;
	int32_t planes = b.has_chroma ? 3 : 1;

	for ( int32_t chunk_y = 0; chunk_y < height_chunks; chunk_y++ ) {
		for ( int32_t chunk_x = 0; chunk_x < width_chunks; chunk_x++ ) {
			int32_t row_chunk = b.row + ( chunk_y << 4 );
			int32_t col_chunk = b.col + ( chunk_x << 4 );

			for ( int32_t plane = 0; plane < planes; plane++ ) {
				int32_t sx = plane ? sequence.sub_x : 0;
				int32_t sy = plane ? sequence.sub_y : 0;
				int32_t size = b.lossless ? 0 : av1_plane_tx_size ( decoder, lane, plane, b.tx_size );
				int32_t step_x = av1_tx_wide [ size ] >> 2;
				int32_t step_y = av1_tx_high [ size ] >> 2;
				int32_t plane_size = av1_subsampled [ chunk_size ] [ sx ] [ sy ];
				int32_t num_w = av1_block_wide [ plane_size ] >> 2;
				int32_t num_h = av1_block_high [ plane_size ] >> 2;

				if ( b.is_inter && !b.lossless && plane == 0 ) {
					av1_transform_tree ( decoder, lane, ( col_chunk >> sx ) * 4, ( row_chunk >> sy ) * 4, num_w * 4, num_h * 4 );
				} else {
					int32_t base_x = ( b.col >> sx ) * 4;
					int32_t base_y = ( b.row >> sy ) * 4;

					for ( int32_t y = 0; y < num_h; y += step_y )
						for ( int32_t x = 0; x < num_w; x += step_x )
							av1_transform_block ( decoder, lane, plane, base_x, base_y, size, x + ( ( chunk_x << 4 ) >> sx ), y + ( ( chunk_y << 4 ) >> sy ) );
				}

				if ( lane.corrupt )
					return;
			}
		}
	}
}