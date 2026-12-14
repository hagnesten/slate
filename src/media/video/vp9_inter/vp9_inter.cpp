#include "media/video/vp9_inter/vp9_inter.h"
#include "media/video/vp9_tables/vp9_tables.h"
#include "media/video/vp9_lookup/vp9_lookup.h"

int32_t media::vp9_plane_width ( const vp9_frame& frame, int32_t plane ) {
	return plane == 0 ? frame.width : ( frame.width + frame.ss_x ) >> frame.ss_x;
}

int32_t media::vp9_plane_height ( const vp9_frame& frame, int32_t plane ) {
	return plane == 0 ? frame.height : ( frame.height + frame.ss_y ) >> frame.ss_y;
}

void media::vp9_inter_block ( const vp9_frame& reference, int32_t plane, int32_t x, int32_t y, int32_t sub_x, int32_t sub_y, int32_t step_x, int32_t step_y, int32_t width, int32_t height, int32_t filter, bool average, uint16_t* out, int32_t stride, int32_t depth ) {
	int32_t middle [ 64 * 135 ];
	int32_t last_x = vp9_plane_width ( reference, plane ) - 1;
	int32_t last_y = vp9_plane_height ( reference, plane ) - 1;
	const uint16_t* pixels = reference.planes [ plane ].data ( );
	int32_t pitch = reference.stride [ plane ];
	int32_t rows = ( ( ( height - 1 ) * step_y + sub_y ) >> 4 ) + 8;
	int32_t top = ( 1 << depth ) - 1;

	for ( int32_t r = 0; r < rows; r++ ) {
		int32_t source_y = y - 3 + r;

		source_y = source_y < 0 ? 0 : source_y > last_y ? last_y : source_y;

		const uint16_t* line = pixels + source_y * pitch;

		for ( int32_t c = 0; c < width; c++ ) {
			int32_t position = sub_x + c * step_x;
			int32_t start = x + ( position >> 4 ) - 3;
			const int16_t* kernel = vp9_filters [ filter ] [ position & 15 ];
			int32_t sum = 0;

			for ( int32_t k = 0; k < 8; k++ ) {
				int32_t source_x = start + k;

				source_x = source_x < 0 ? 0 : source_x > last_x ? last_x : source_x;
				sum += line [ source_x ] * kernel [ k ];
			}

			sum = ( sum + 64 ) >> 7;
			middle [ r * 64 + c ] = sum < 0 ? 0 : sum > top ? top : sum;
		}
	}

	for ( int32_t c = 0; c < width; c++ ) {
		for ( int32_t r = 0; r < height; r++ ) {
			int32_t position = sub_y + r * step_y;
			const int32_t* column = middle + ( position >> 4 ) * 64 + c;
			const int16_t* kernel = vp9_filters [ filter ] [ position & 15 ];
			int32_t sum = 0;

			for ( int32_t k = 0; k < 8; k++ )
				sum += column [ k * 64 ] * kernel [ k ];

			sum = ( sum + 64 ) >> 7;
			sum = sum < 0 ? 0 : sum > top ? top : sum;

			uint16_t& into = out [ r * stride + c ];

			into = static_cast < uint16_t > ( average ? ( into + sum + 1 ) >> 1 : sum );
		}
	}
}

media::vp9_mv media::vp9_split_mv ( const vp9_block& info, int32_t ref, int32_t block, int32_t ss_x, int32_t ss_y ) {
	vp9_mv result;
	int32_t kind = ( ss_x << 1 ) | ss_y;

	if ( kind == 0 )
		return info.sub_mvs [ block ] [ ref ];

	if ( kind == 3 ) {
		int32_t row = 0;
		int32_t col = 0;

		for ( int32_t i = 0; i < 4; i++ ) {
			row += info.sub_mvs [ i ] [ ref ].row;
			col += info.sub_mvs [ i ] [ ref ].col;
		}

		result.row = static_cast < int16_t > ( ( row < 0 ? row - 2 : row + 2 ) / 4 );
		result.col = static_cast < int16_t > ( ( col < 0 ? col - 2 : col + 2 ) / 4 );

		return result;
	}

	int32_t other = kind == 1 ? block + 2 : block + 1;
	int32_t row = info.sub_mvs [ block ] [ ref ].row + info.sub_mvs [ other ] [ ref ].row;
	int32_t col = info.sub_mvs [ block ] [ ref ].col + info.sub_mvs [ other ] [ ref ].col;

	result.row = static_cast < int16_t > ( ( row < 0 ? row - 1 : row + 1 ) / 2 );
	result.col = static_cast < int16_t > ( ( col < 0 ? col - 1 : col + 1 ) / 2 );

	return result;
}

void media::vp9_predict_inter ( vp9_decoder& with, vp9_lane& lane, const vp9_block& info, int32_t mi_row, int32_t mi_col ) {
	vp9_frame& current = with.pool [ with.current ];
	int32_t wide = vp9_wide_8x8 [ info.size ];
	int32_t high = vp9_high_8x8 [ info.size ];
	int32_t to_left = -( mi_col * 64 );
	int32_t to_right = ( with.mi_cols - wide - mi_col ) * 64;
	int32_t to_top = -( mi_row * 64 );
	int32_t to_bottom = ( with.mi_rows - high - mi_row ) * 64;

	for ( int32_t ref = 0; ref < ( info.ref [ 1 ] > 0 ? 2 : 1 ); ref++ ) {
		int32_t slot = with.ref_map [ with.ref_index [ info.ref [ ref ] - 1 ] ];

		if ( slot < 0 )
			continue;

		const vp9_frame& reference = with.pool [ slot ];

		if ( 2 * with.width < reference.width || 2 * with.height < reference.height || with.width > 16 * reference.width || with.height > 16 * reference.height ) {
			lane.corrupt = true;

			continue;
		}

		int64_t scale_x = ( static_cast < int64_t > ( reference.width ) << 14 ) / with.width;
		int64_t scale_y = ( static_cast < int64_t > ( reference.height ) << 14 ) / with.height;
		bool scaled = scale_x != ( 1 << 14 ) || scale_y != ( 1 << 14 );

		for ( int32_t plane = 0; plane < 3; plane++ ) {
			int32_t ss_x = plane ? with.ss_x : 0;
			int32_t ss_y = plane ? with.ss_y : 0;
			int32_t across = ( wide * 2 ) >> ss_x;
			int32_t down = ( high * 2 ) >> ss_y;
			int32_t block_w = across * 4;
			int32_t block_h = down * 4;
			int32_t origin_x = ( mi_col * 8 ) >> ss_x;
			int32_t origin_y = ( mi_row * 8 ) >> ss_y;
			bool small = info.size < 3;
			int32_t pieces_x = small ? across : 1;
			int32_t pieces_y = small ? down : 1;
			int32_t piece_w = small ? 4 : block_w;
			int32_t piece_h = small ? 4 : block_h;
			int32_t index = 0;

			for ( int32_t py = 0; py < pieces_y; py++ ) {
				for ( int32_t px = 0; px < pieces_x; px++ ) {
					vp9_mv mv = small ? vp9_split_mv ( info, ref, index++, ss_x, ss_y ) : info.mv [ ref ];
					int32_t offset_x = px * 4;
					int32_t offset_y = py * 4;
					int32_t start_x = 0;
					int32_t start_y = 0;
					int32_t sub_x = 0;
					int32_t sub_y = 0;
					int32_t step_x = 16;
					int32_t step_y = 16;

					if ( !scaled ) {
						int32_t col = mv.col * ( 1 << ( 1 - ss_x ) );
						int32_t row = mv.row * ( 1 << ( 1 - ss_y ) );

						start_x = origin_x + offset_x + ( col >> 4 );
						start_y = origin_y + offset_y + ( row >> 4 );
						sub_x = col & 15;
						sub_y = row & 15;
					} else {
						int32_t spel_left = ( 4 + block_w ) << 4;
						int32_t spel_top = ( 4 + block_h ) << 4;
						int32_t col = mv.col * ( 1 << ( 1 - ss_x ) );
						int32_t row = mv.row * ( 1 << ( 1 - ss_y ) );
						int32_t low_col = to_left * ( 1 << ( 1 - ss_x ) ) - spel_left;
						int32_t high_col = to_right * ( 1 << ( 1 - ss_x ) ) + spel_left - 16;
						int32_t low_row = to_top * ( 1 << ( 1 - ss_y ) ) - spel_top;
						int32_t high_row = to_bottom * ( 1 << ( 1 - ss_y ) ) + spel_top - 16;

						col = col < low_col ? low_col : col > high_col ? high_col : col;
						row = row < low_row ? low_row : row > high_row ? high_row : row;

						int32_t scaled_col = static_cast < int32_t > ( col * scale_x >> 14 ) + ( static_cast < int32_t > ( static_cast < int64_t > ( ( mi_col * 8 + offset_x ) << 4 ) * scale_x >> 14 ) & 15 );
						int32_t scaled_row = static_cast < int32_t > ( row * scale_y >> 14 ) + ( static_cast < int32_t > ( static_cast < int64_t > ( ( mi_row * 8 + offset_y ) << 4 ) * scale_y >> 14 ) & 15 );

						start_x = static_cast < int32_t > ( ( origin_x + offset_x ) * scale_x >> 14 ) + ( scaled_col >> 4 );
						start_y = static_cast < int32_t > ( ( origin_y + offset_y ) * scale_y >> 14 ) + ( scaled_row >> 4 );
						sub_x = scaled_col & 15;
						sub_y = scaled_row & 15;
						step_x = static_cast < int32_t > ( 16 * scale_x >> 14 );
						step_y = static_cast < int32_t > ( 16 * scale_y >> 14 );
					}

					int32_t stride = current.stride [ plane ];
					uint16_t* out = current.planes [ plane ].data ( ) + ( origin_y + offset_y ) * stride + origin_x + offset_x;

					vp9_inter_block ( reference, plane, start_x, start_y, sub_x, sub_y, step_x, step_y, piece_w, piece_h, info.filter, ref == 1, out, stride, with.depth );
				}
			}
		}
	}
}