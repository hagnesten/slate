#include "media/video/avc/avc_motion/avc_motion.h"
#include "media/video/avc/avc_macroblock/avc_macroblock.h"
#include "media/video/avc/avc_reference/avc_reference.h"
#include "media/video/avc/avc_frames/avc_frames.h"
#include "media/video/avc/avc_planes/avc_planes.h"
#include "base/math/math.h"

void media::avc_store_motion ( avc_block& block, int32_t list, int32_t x4, int32_t y4, int32_t w4, int32_t h4, int32_t reference, int32_t mx, int32_t my ) {
	for ( int32_t y = 0; y < h4; y++ ) {
		for ( int32_t x = 0; x < w4; x++ ) {
			int32_t index = avc_luma_index ( x4 + x, y4 + y );

			block.vectors [ list ] [ index ] [ 0 ] = static_cast < int16_t > ( mx );
			block.vectors [ list ] [ index ] [ 1 ] = static_cast < int16_t > ( my );
			block.refs [ list ] [ ( ( y4 + y ) >> 1 ) * 2 + ( ( x4 + x ) >> 1 ) ] = static_cast < int8_t > ( reference );
		}
	}
}

bool media::avc_neighbor_motion ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t x, int32_t y, int32_t& reference, int32_t& mx, int32_t& my ) {
	int32_t nx = 0;
	int32_t ny = 0;
	int32_t neighbor = avc_locate ( decoder, address, x, y, 16, 16, nx, ny );

	reference = -1;
	mx = 0;
	my = 0;

	if ( neighbor < 0 )
		return false;

	const avc_block& block = decoder.blocks [ neighbor ];
	int32_t index = avc_luma_index ( nx / 4, ny / 4 );

	if ( block.intra )
		return true;

	reference = block.refs [ list ] [ ( ny / 8 ) * 2 + nx / 8 ];

	if ( reference >= 0 ) {
		mx = block.vectors [ list ] [ index ] [ 0 ];
		my = block.vectors [ list ] [ index ] [ 1 ];

		if ( decoder.mbaff && decoder.blocks [ address ].field && !block.field ) {
			my = my / 2;
			reference *= 2;
		} else if ( decoder.mbaff && !decoder.blocks [ address ].field && block.field ) {
			my *= 2;
			reference /= 2;
		}
	}

	return true;
}

void media::avc_predict_vector ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t reference, int32_t x4, int32_t y4, int32_t w4, int32_t h4, int32_t& px, int32_t& py ) {
	int32_t refs [ 3 ] = { };
	int32_t vx [ 3 ] = { };
	int32_t vy [ 3 ] = { };
	bool seen [ 3 ] = { };
	int32_t start = avc_luma_index ( x4, y4 );

	seen [ 0 ] = avc_neighbor_motion ( decoder, address, list, x4 * 4 - 1, y4 * 4, refs [ 0 ], vx [ 0 ], vy [ 0 ] );
	seen [ 1 ] = avc_neighbor_motion ( decoder, address, list, x4 * 4, y4 * 4 - 1, refs [ 1 ], vx [ 1 ], vy [ 1 ] );

	int32_t cx = ( x4 + w4 ) * 4;
	int32_t cy = y4 * 4 - 1;
	bool inside = cx >= 0 && cx < 16 && cy >= 0 && cy < 16;

	if ( inside && avc_luma_index ( cx / 4, cy / 4 ) > start )
		seen [ 2 ] = false;
	else
		seen [ 2 ] = avc_neighbor_motion ( decoder, address, list, cx, cy, refs [ 2 ], vx [ 2 ], vy [ 2 ] );

	if ( !seen [ 2 ] )
		seen [ 2 ] = avc_neighbor_motion ( decoder, address, list, x4 * 4 - 1, y4 * 4 - 1, refs [ 2 ], vx [ 2 ], vy [ 2 ] );

	if ( w4 == 4 && h4 == 2 ) {
		int32_t side = y4 == 0 ? 1 : 0;

		if ( refs [ side ] == reference ) {
			px = vx [ side ];
			py = vy [ side ];

			return;
		}
	}

	if ( w4 == 2 && h4 == 4 ) {
		int32_t side = x4 == 0 ? 0 : 2;

		if ( refs [ side ] == reference ) {
			px = vx [ side ];
			py = vy [ side ];

			return;
		}
	}

	if ( !seen [ 1 ] && !seen [ 2 ] && seen [ 0 ] ) {
		refs [ 1 ] = refs [ 2 ] = refs [ 0 ];
		vx [ 1 ] = vx [ 2 ] = vx [ 0 ];
		vy [ 1 ] = vy [ 2 ] = vy [ 0 ];
	}

	int32_t matches = ( refs [ 0 ] == reference ? 1 : 0 ) + ( refs [ 1 ] == reference ? 1 : 0 ) + ( refs [ 2 ] == reference ? 1 : 0 );

	if ( matches == 1 ) {
		int32_t side = refs [ 0 ] == reference ? 0 : refs [ 1 ] == reference ? 1 : 2;

		px = vx [ side ];
		py = vy [ side ];

		return;
	}

	px = base::most ( base::least ( vx [ 0 ], vx [ 1 ] ), base::least ( base::most ( vx [ 0 ], vx [ 1 ] ), vx [ 2 ] ) );
	py = base::most ( base::least ( vy [ 0 ], vy [ 1 ] ), base::least ( base::most ( vy [ 0 ], vy [ 1 ] ), vy [ 2 ] ) );
}

void media::avc_skip_motion ( avc_decoder& decoder, int32_t address ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t refs [ 2 ] = { };
	int32_t vx [ 2 ] = { };
	int32_t vy [ 2 ] = { };
	bool left = avc_neighbor_motion ( decoder, address, 0, -1, 0, refs [ 0 ], vx [ 0 ], vy [ 0 ] );
	bool top = avc_neighbor_motion ( decoder, address, 0, 0, -1, refs [ 1 ], vx [ 1 ], vy [ 1 ] );
	int32_t mx = 0;
	int32_t my = 0;

	if ( left && top && !( refs [ 0 ] == 0 && vx [ 0 ] == 0 && vy [ 0 ] == 0 ) && !( refs [ 1 ] == 0 && vx [ 1 ] == 0 && vy [ 1 ] == 0 ) )
		avc_predict_vector ( decoder, address, 0, 0, 0, 0, 4, 4, mx, my );

	avc_store_motion ( block, 0, 0, 0, 4, 4, 0, mx, my );
}

int32_t media::avc_colocated ( const avc_decoder& decoder, int32_t address, int32_t x4, int32_t y4, int32_t& mx, int32_t& my, int32_t& reference, bool& moving, int32_t& scale_kind ) {
	mx = 0;
	my = 0;
	reference = -1;
	moving = true;

	if ( decoder.list_count [ 1 ] < 1 || decoder.lists [ 1 ] [ 0 ] < 0 )
		return -1;

	const avc_frame& column = decoder.store [ decoder.lists [ 1 ] [ 0 ] ];
	const avc_frame& now = decoder.store [ decoder.current ];
	int32_t column_parity = decoder.list_parity [ 1 ] [ 0 ];
	int32_t width = decoder.width_mbs;
	int32_t half = width * ( decoder.sequence->height_mbs / 2 );
	int32_t cx = decoder.sequence->direct8 ? ( x4 >> 1 ) * 3 : x4;
	int32_t cy = decoder.sequence->direct8 ? ( y4 >> 1 ) * 3 : y4;
	int32_t y_col = cy * 4;
	int32_t place = address;
	int32_t row = y_col;
	int32_t top_gap = column.top - now.order;
	int32_t bottom_gap = column.bottom - now.order;
	int32_t nearest = ( top_gap < 0 ? -top_gap : top_gap ) < ( bottom_gap < 0 ? -bottom_gap : bottom_gap ) ? 0 : 1;
	bool field = decoder.blocks [ address ].field;

	scale_kind = 0;

	if ( decoder.field_picture ) {
		if ( column.field_coded ) {
			place = column_parity * half + address;
		} else if ( column.adaptive ) {
			if ( column.fields [ 2 * address ] != 0 ) {
				place = 2 * address + decoder.parity;
			} else {
				place = 2 * address + y_col / 8;
				row = ( 2 * y_col ) % 16;
				scale_kind = 1;
			}
		} else {
			place = 2 * width * ( address / width ) + ( address % width ) + width * ( y_col / 8 );
			row = ( 2 * y_col ) % 16;
			scale_kind = 1;
		}
	} else if ( column.field_coded ) {
		if ( !decoder.mbaff ) {
			place = nearest * half + width * ( address / ( 2 * width ) ) + ( address % width );
			row = 8 * ( ( address / width ) % 2 ) + 4 * ( y_col / 8 );
			scale_kind = 2;
		} else if ( field ) {
			place = ( address % 2 ) * half + address / 2;
		} else {
			place = nearest * half + address / 2;
			row = 8 * ( address % 2 ) + 4 * ( y_col / 8 );
			scale_kind = 2;
		}
	} else if ( decoder.mbaff && column.adaptive ) {
		bool column_field = column.fields [ address ] != 0;

		if ( !field && column_field ) {
			place = 2 * ( address / 2 ) + nearest;
			row = 8 * ( address % 2 ) + 4 * ( y_col / 8 );
			scale_kind = 2;
		} else if ( field && !column_field ) {
			place = 2 * ( address / 2 ) + y_col / 8;
			row = ( 2 * y_col ) % 16;
			scale_kind = 1;
		}
	}

	place += avc_plane_offset ( decoder );

	int32_t index = avc_luma_index ( cx, row / 4 );
	int64_t at = static_cast < int64_t > ( place ) * 16 + index;

	if ( column.intra.empty ( ) || place >= column.intra.count ( ) || column.intra [ place ] )
		return -1;

	int32_t list = column.indexes [ at * 2 ] >= 0 ? 0 : 1;
	bool short_term = column_parity >= 0 ? column.marks [ column_parity ] == 1 : avc_frame_kind ( column, 1 );

	reference = column.indexes [ at * 2 + list ];
	mx = column.vectors [ at * 4 + list * 2 ];
	my = column.vectors [ at * 4 + list * 2 + 1 ];
	moving = !( short_term && reference == 0 && mx >= -1 && mx <= 1 && my >= -1 && my <= 1 );

	return column.targets [ at * 2 + list ];
}

void media::avc_spatial_direct ( avc_decoder& decoder, int32_t address, int32_t sub ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t chosen [ 2 ] = { -1, -1 };
	int32_t vectors [ 2 ] [ 2 ] = { };

	for ( int32_t list = 0; list < 2; list++ ) {
		int32_t refs [ 3 ] = { };
		int32_t vx = 0;
		int32_t vy = 0;

		avc_neighbor_motion ( decoder, address, list, -1, 0, refs [ 0 ], vx, vy );
		avc_neighbor_motion ( decoder, address, list, 0, -1, refs [ 1 ], vx, vy );

		if ( !avc_neighbor_motion ( decoder, address, list, 16, -1, refs [ 2 ], vx, vy ) )
			avc_neighbor_motion ( decoder, address, list, -1, -1, refs [ 2 ], vx, vy );

		for ( int32_t k = 0; k < 3; k++ ) {
			int32_t a = chosen [ list ];
			int32_t b = refs [ k ];

			chosen [ list ] = a >= 0 && b >= 0 ? base::least ( a, b ) : base::most ( a, b );
		}
	}

	bool zero = chosen [ 0 ] < 0 && chosen [ 1 ] < 0;

	if ( zero ) {
		chosen [ 0 ] = 0;
		chosen [ 1 ] = 0;
	}

	for ( int32_t list = 0; list < 2 && !zero; list++ )
		if ( chosen [ list ] >= 0 )
			avc_predict_vector ( decoder, address, list, chosen [ list ], 0, 0, 4, 4, vectors [ list ] [ 0 ], vectors [ list ] [ 1 ] );

	for ( int32_t i8 = 0; i8 < 4; i8++ ) {
		if ( sub >= 0 && i8 != sub )
			continue;

		for ( int32_t k = 0; k < 4; k++ ) {
			int32_t x4 = ( i8 & 1 ) * 2 + ( k & 1 );
			int32_t y4 = ( i8 >> 1 ) * 2 + ( k >> 1 );
			int32_t mx = 0;
			int32_t my = 0;
			int32_t reference = -1;
			int32_t scale_kind = 0;
			bool moving = true;

			avc_colocated ( decoder, address, x4, y4, mx, my, reference, moving, scale_kind );

			for ( int32_t list = 0; list < 2; list++ ) {
				bool still = zero || ( chosen [ list ] == 0 && !moving );
				int32_t vx = chosen [ list ] < 0 || still ? 0 : vectors [ list ] [ 0 ];
				int32_t vy = chosen [ list ] < 0 || still ? 0 : vectors [ list ] [ 1 ];

				avc_store_motion ( block, list, x4, y4, 1, 1, chosen [ list ], vx, vy );
			}
		}
	}
}

void media::avc_temporal_direct ( avc_decoder& decoder, int32_t address, int32_t sub ) {
	avc_block& block = decoder.blocks [ address ];
	const avc_frame& now = decoder.store [ decoder.current ];

	if ( decoder.list_count [ 0 ] < 1 || decoder.list_count [ 1 ] < 1 || decoder.lists [ 0 ] [ 0 ] < 0 || decoder.lists [ 1 ] [ 0 ] < 0 )
		return;

	for ( int32_t i8 = 0; i8 < 4; i8++ ) {
		if ( sub >= 0 && i8 != sub )
			continue;

		for ( int32_t k = 0; k < 4; k++ ) {
			int32_t x4 = ( i8 & 1 ) * 2 + ( k & 1 );
			int32_t y4 = ( i8 >> 1 ) * 2 + ( k >> 1 );
			int32_t mx = 0;
			int32_t my = 0;
			int32_t reference = -1;
			int32_t scale_kind = 0;
			bool moving = true;
			int32_t target = avc_colocated ( decoder, address, x4, y4, mx, my, reference, moving, scale_kind );
			int32_t now_parity = avc_now_parity ( decoder, address );
			int32_t target_id = target >= 0 ? target >> 2 : -1;
			int32_t target_parity = target >= 0 ? ( target & 3 ) - 1 : -1;
			int32_t first = 0;

			if ( reference >= 0 && decoder.field_picture ) {
				first = base::most ( avc_find_reference ( decoder, 0, target_id, scale_kind == 1 ? decoder.parity : target_parity ), 0 );
			} else if ( reference >= 0 ) {
				int32_t frame_index = base::most ( avc_find_reference ( decoder, 0, target_id, -1 ), 0 );

				first = now_parity < 0 ? frame_index : scale_kind == 1 || target_parity == now_parity ? frame_index << 1 : ( frame_index << 1 ) + 1;
			}

			if ( scale_kind == 1 )
				my = my / 2;
			else if ( scale_kind == 2 )
				my *= 2;

			int32_t earlier_slot = -1;
			int32_t earlier_parity = -1;
			int32_t later_slot = -1;
			int32_t later_parity = -1;

			if ( !avc_reference_of ( decoder, address, 0, first, earlier_slot, earlier_parity ) || !avc_reference_of ( decoder, address, 1, 0, later_slot, later_parity ) )
				continue;

			const avc_frame& earlier = decoder.store [ earlier_slot ];
			const avc_frame& later = decoder.store [ later_slot ];
			int32_t now_order = avc_field_order ( now, now_parity );
			int32_t earlier_order = avc_field_order ( earlier, earlier_parity );
			int32_t later_order = avc_field_order ( later, later_parity );
			int32_t tb = base::clamp ( now_order - earlier_order, -128, 127 );
			int32_t td = base::clamp ( later_order - earlier_order, -128, 127 );
			int32_t vx [ 2 ] = { mx, 0 };
			int32_t vy [ 2 ] = { my, 0 };

			if ( !avc_long_term ( earlier, earlier_parity ) && td != 0 ) {
				int32_t tx = ( 16384 + ( td < 0 ? -td : td ) / 2 ) / td;
				int32_t scale = base::clamp ( ( tb * tx + 32 ) >> 6, -1024, 1023 );

				vx [ 0 ] = ( scale * mx + 128 ) >> 8;
				vy [ 0 ] = ( scale * my + 128 ) >> 8;
				vx [ 1 ] = vx [ 0 ] - mx;
				vy [ 1 ] = vy [ 0 ] - my;
			}

			avc_store_motion ( block, 0, x4, y4, 1, 1, first, vx [ 0 ], vy [ 0 ] );
			avc_store_motion ( block, 1, x4, y4, 1, 1, 0, vx [ 1 ], vy [ 1 ] );
		}
	}
}

void media::avc_direct_motion ( avc_decoder& decoder, int32_t address, int32_t sub ) {
	if ( decoder.head.spatial )
		avc_spatial_direct ( decoder, address, sub );
	else
		avc_temporal_direct ( decoder, address, sub );
}