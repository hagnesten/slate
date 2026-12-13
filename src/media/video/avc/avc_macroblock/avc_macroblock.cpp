#include "media/video/avc/avc_macroblock/avc_macroblock.h"
#include "media/video/avc/avc_cabac/avc_cabac.h"
#include "media/video/avc/avc_cavlc/avc_cavlc.h"
#include "media/video/avc/avc_reader/avc_reader.h"
#include "media/video/avc/avc_motion/avc_motion.h"
#include "media/video/avc/avc_constants/avc_constants.h"
#include "base/math/math.h"

const uint8_t media::avc_b_parts [ 23 ] [ 2 ] = {
	{ 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 1, 1 }, { 1, 1 }, { 2, 2 }, { 2, 2 }, { 1, 2 }, { 1, 2 }, { 2, 1 }, { 2, 1 },
	{ 1, 3 }, { 1, 3 }, { 2, 3 }, { 2, 3 }, { 3, 1 }, { 3, 1 }, { 3, 2 }, { 3, 2 }, { 3, 3 }, { 3, 3 }, { 0, 0 }
};

const uint8_t media::avc_b_subs [ 13 ] [ 2 ] = {
	{ 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 1, 1 }, { 1, 2 }, { 2, 1 }, { 2, 2 }, { 3, 1 }, { 3, 2 }, { 1, 3 }, { 2, 3 }, { 3, 3 }
};

int32_t media::avc_luma_index ( int32_t x4, int32_t y4 ) {
	return 8 * ( y4 >> 1 ) + 4 * ( x4 >> 1 ) + 2 * ( y4 & 1 ) + ( x4 & 1 );
}

int32_t media::avc_chroma_index ( int32_t x4, int32_t y4 ) {
	return ( y4 >> 1 ) * 4 + ( y4 & 1 ) * 2 + x4;
}

bool media::avc_available ( const avc_decoder& decoder, int32_t address, int32_t neighbor ) {
	if ( neighbor == address )
		return true;

	return neighbor >= 0 && neighbor < address && decoder.blocks [ neighbor ].slice == decoder.blocks [ address ].slice;
}

int32_t media::avc_pair_neighbor ( const avc_decoder& decoder, int32_t address, int32_t dx, int32_t dy ) {
	int32_t pair = address / 2;
	int32_t mx = pair % decoder.width_mbs;
	int32_t my = pair / decoder.width_mbs;

	if ( mx + dx < 0 || mx + dx >= decoder.width_mbs || my + dy < 0 )
		return -1;

	int32_t top = 2 * ( ( my + dy ) * decoder.width_mbs + mx + dx );

	return avc_available ( decoder, address, top ) ? top : -1;
}

int32_t media::avc_mbaff_locate ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y, int32_t width, int32_t height, int32_t& nx, int32_t& ny ) {
	bool frame = !decoder.blocks [ address ].field;
	bool top = address % 2 == 0;
	int32_t result = -1;
	int32_t row = y;

	nx = ( x + width ) % width;

	if ( x >= 0 && x < width && y >= 0 && y < height ) {
		nx = x;
		ny = y;

		return address;
	}

	if ( y >= height || ( x >= width && y >= 0 ) )
		return -1;

	if ( x < 0 && y < 0 ) {
		if ( frame && top ) {
			result = avc_pair_neighbor ( decoder, address, -1, -1 );
			result = result >= 0 ? result + 1 : -1;
		} else if ( frame ) {
			result = avc_pair_neighbor ( decoder, address, -1, 0 );

			if ( result >= 0 && decoder.blocks [ result ].field ) {
				result++;
				row = ( y + height ) >> 1;
			}
		} else if ( top ) {
			result = avc_pair_neighbor ( decoder, address, -1, -1 );

			if ( result >= 0 && !decoder.blocks [ result ].field ) {
				result++;
				row = 2 * y;
			}
		} else {
			result = avc_pair_neighbor ( decoder, address, -1, -1 );
			result = result >= 0 ? result + 1 : -1;
		}
	} else if ( x < 0 ) {
		result = avc_pair_neighbor ( decoder, address, -1, 0 );

		if ( result >= 0 ) {
			bool other_frame = !decoder.blocks [ result ].field;

			if ( frame && top ) {
				if ( !other_frame ) {
					result += y % 2;
					row = y >> 1;
				}
			} else if ( frame ) {
				if ( other_frame ) {
					result++;
				} else {
					result += y % 2;
					row = ( y + height ) >> 1;
				}
			} else if ( top ) {
				if ( other_frame ) {
					result += y < height / 2 ? 0 : 1;
					row = y < height / 2 ? y << 1 : ( y << 1 ) - height;
				}
			} else if ( other_frame ) {
				result += y < height / 2 ? 0 : 1;
				row = y < height / 2 ? ( y << 1 ) + 1 : ( y << 1 ) + 1 - height;
			} else {
				result++;
			}
		}
	} else if ( x < width ) {
		if ( frame && !top ) {
			result = address - 1;
		} else if ( frame || !top ) {
			result = avc_pair_neighbor ( decoder, address, 0, -1 );
			result = result >= 0 ? result + 1 : -1;
		} else {
			result = avc_pair_neighbor ( decoder, address, 0, -1 );

			if ( result >= 0 && !decoder.blocks [ result ].field ) {
				result++;
				row = 2 * y;
			}
		}
	} else {
		if ( frame && !top )
			return -1;

		if ( frame || !top ) {
			result = avc_pair_neighbor ( decoder, address, 1, -1 );
			result = result >= 0 ? result + 1 : -1;
		} else {
			result = avc_pair_neighbor ( decoder, address, 1, -1 );

			if ( result >= 0 && !decoder.blocks [ result ].field ) {
				result++;
				row = 2 * y;
			}
		}
	}

	ny = ( row + height ) % height;

	return result;
}

int64_t media::avc_sample_at ( const avc_decoder& decoder, int32_t address, int32_t plane, int32_t x, int32_t y ) {
	const avc_frame& frame = decoder.store [ decoder.current ];
	bool chroma = plane > 0 && decoder.sequence->chroma != 3;
	int32_t mb_w = chroma ? avc_chroma_width ( decoder ) : 16;
	int32_t mb_h = chroma ? avc_chroma_height ( decoder ) : 16;
	int32_t stride = plane == 0 ? frame.width : frame.chroma_width;

	if ( decoder.field_picture )
		return static_cast < int64_t > ( 2 * ( ( address / decoder.width_mbs ) * mb_h + y ) + decoder.parity ) * stride + ( address % decoder.width_mbs ) * mb_w + x;

	if ( !decoder.mbaff )
		return static_cast < int64_t > ( ( address / decoder.width_mbs ) * mb_h + y ) * stride + ( address % decoder.width_mbs ) * mb_w + x;

	int32_t pair = address / 2;
	int32_t ox = ( pair % decoder.width_mbs ) * mb_w;
	int32_t oy = ( pair / decoder.width_mbs ) * mb_h * 2;
	int32_t row = decoder.blocks [ address ].field ? oy + ( address % 2 ) + 2 * y : oy + ( address % 2 ) * mb_h + y;

	return static_cast < int64_t > ( row ) * stride + ox + x;
}

int32_t media::avc_owner ( const avc_decoder& decoder, int32_t plane, int32_t px, int32_t py, int32_t& x, int32_t& y ) {
	bool chroma = plane > 0 && decoder.sequence->chroma != 3;
	int32_t mb_w = chroma ? avc_chroma_width ( decoder ) : 16;
	int32_t mb_h = chroma ? avc_chroma_height ( decoder ) : 16;

	x = px % mb_w;

	if ( decoder.field_picture ) {
		y = ( py / 2 ) % mb_h;

		return ( ( py / 2 ) / mb_h ) * decoder.width_mbs + px / mb_w;
	}

	if ( !decoder.mbaff ) {
		y = py % mb_h;

		return ( py / mb_h ) * decoder.width_mbs + px / mb_w;
	}

	int32_t top = 2 * ( ( py / ( 2 * mb_h ) ) * decoder.width_mbs + px / mb_w );
	int32_t inside = py % ( 2 * mb_h );

	if ( decoder.blocks [ top ].field ) {
		y = inside / 2;

		return top + inside % 2;
	}

	y = inside % mb_h;

	return top + inside / mb_h;
}

bool media::avc_infer_field ( const avc_decoder& decoder, int32_t address ) {
	int32_t left = avc_pair_neighbor ( decoder, address - address % 2, -1, 0 );

	if ( left >= 0 )
		return decoder.blocks [ left ].field;

	int32_t above = avc_pair_neighbor ( decoder, address - address % 2, 0, -1 );

	return above >= 0 && decoder.blocks [ above ].field;
}

int32_t media::avc_locate ( const avc_decoder& decoder, int32_t address, int32_t x, int32_t y, int32_t width, int32_t height, int32_t& nx, int32_t& ny ) {
	if ( decoder.mbaff )
		return avc_mbaff_locate ( decoder, address, x, y, width, height, nx, ny );

	int32_t mx = address % decoder.width_mbs;
	int32_t my = address / decoder.width_mbs;
	int32_t tx = mx;
	int32_t ty = my;

	nx = ( x + width ) % width;
	ny = ( y + height ) % height;

	if ( x >= 0 && x < width && y >= 0 && y < height )
		return address;

	if ( y >= height || ( x >= width && y >= 0 ) )
		return -1;

	tx += x < 0 ? -1 : x >= width ? 1 : 0;
	ty += y < 0 ? -1 : 0;

	if ( tx < 0 || tx >= decoder.width_mbs || ty < 0 )
		return -1;

	int32_t neighbor = ty * decoder.width_mbs + tx;

	return avc_available ( decoder, address, neighbor ) ? neighbor : -1;
}

int32_t media::avc_chroma_width ( const avc_decoder& decoder ) {
	return decoder.sequence->chroma == 3 ? 16 : 8;
}

int32_t media::avc_chroma_height ( const avc_decoder& decoder ) {
	return decoder.sequence->chroma == 1 ? 8 : 16;
}

int32_t media::avc_total_context ( const avc_decoder& decoder, int32_t address, int32_t component, int32_t x4, int32_t y4, bool chroma ) {
	int32_t width = chroma ? avc_chroma_width ( decoder ) : 16;
	int32_t height = chroma ? avc_chroma_height ( decoder ) : 16;
	int32_t counts [ 2 ] = { };
	bool seen [ 2 ] = { };

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, x4 * 4 - ( side == 0 ? 1 : 0 ), y4 * 4 - ( side == 1 ? 1 : 0 ), width, height, nx, ny );

		if ( neighbor < 0 )
			continue;

		const avc_block& block = decoder.blocks [ neighbor ];
		int32_t index = chroma ? avc_chroma_index ( nx / 4, ny / 4 ) : avc_luma_index ( nx / 4, ny / 4 );

		seen [ side ] = true;
		counts [ side ] = block.pcm ? 16 : block.counts [ component ] [ index ];
	}

	if ( seen [ 0 ] && seen [ 1 ] )
		return ( counts [ 0 ] + counts [ 1 ] + 1 ) >> 1;

	return seen [ 0 ] ? counts [ 0 ] : seen [ 1 ] ? counts [ 1 ] : 0;
}

bool media::avc_coded_bit ( const avc_block& block, int32_t category, int32_t component, int32_t index ) {
	int32_t position = 0;

	if ( category == 0 || category == 3 || category == 6 || category == 10 )
		position = 16 + component;
	else
		position = component == 0 ? index : component == 1 ? 19 + index : 35 + index;

	return ( block.coded >> position & 1 ) != 0;
}

int32_t media::avc_component_of ( int32_t category ) {
	return category < 6 ? 0 : category < 10 ? 1 : 2;
}

int32_t media::avc_flag_increment ( const avc_decoder& decoder, int32_t address, int32_t category, int32_t component, int32_t x, int32_t y, bool chroma ) {
	int32_t width = chroma ? avc_chroma_width ( decoder ) : 16;
	int32_t height = chroma ? avc_chroma_height ( decoder ) : 16;
	const avc_block& current = decoder.blocks [ address ];
	bool dc = category == 0 || category == 3 || category == 6 || category == 10;
	bool wide = category == 5 || category == 9 || category == 13;
	int32_t increment = 0;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, dc ? -( side == 0 ? 1 : 0 ) : x - ( side == 0 ? 1 : 0 ), dc ? -( side == 1 ? 1 : 0 ) : y - ( side == 1 ? 1 : 0 ), width, height, nx, ny );
		int32_t condition = 0;

		if ( neighbor < 0 ) {
			condition = current.intra ? 1 : 0;
		} else {
			const avc_block& block = decoder.blocks [ neighbor ];
			int32_t index = chroma ? avc_chroma_index ( nx / 4, ny / 4 ) : avc_luma_index ( nx / 4, ny / 4 );

			if ( block.pcm )
				condition = 1;
			else if ( block.skip && neighbor != address )
				condition = 0;
			else if ( wide && neighbor != address && !block.wide )
				condition = 0;
			else
				condition = avc_coded_bit ( block, category, component, index ) ? 1 : 0;
		}

		increment += condition << side;
	}

	return increment;
}

void media::avc_mark_dirty ( avc_decoder& decoder, const int32_t* at, int32_t count ) {
	const int32_t* first = reinterpret_cast < const int32_t* > ( &decoder.work );
	int64_t offset = at - first;
	int64_t room = static_cast < int64_t > ( sizeof ( avc_residual ) / sizeof ( int32_t ) );

	if ( offset < 0 || offset + count > room || decoder.dirties >= 192 ) {
		decoder.dirty_all = true;

		return;
	}

	decoder.dirty_at [ decoder.dirties ] = static_cast < int32_t > ( offset );
	decoder.dirty_count [ decoder.dirties ] = count;
	decoder.dirties++;
}

void media::avc_residual_clear ( avc_decoder& decoder ) {
	avc_residual& work = decoder.work;

	if ( decoder.dirty_all ) {
		work = avc_residual { };
	} else {
		int32_t* first = reinterpret_cast < int32_t* > ( &work );

		for ( int32_t i = 0; i < decoder.dirties; i++ )
			for ( int32_t k = 0; k < decoder.dirty_count [ i ]; k++ )
				first [ decoder.dirty_at [ i ] + k ] = 0;

		if ( decoder.dirty_pcm )
			for ( int32_t c = 0; c < 3; c++ )
				for ( int32_t i = 0; i < 256; i++ )
					work.pcm [ c ] [ i ] = 0;

		for ( int32_t c = 0; c < 3; c++ )
			work.has_dc [ c ] = false;

		work.mb_type = 0;
		work.i16_mode = 0;

		for ( int32_t i = 0; i < 4; i++ ) {
			work.subs [ i ] = 0;
			work.refs [ 0 ] [ i ] = 0;
			work.refs [ 1 ] [ i ] = 0;
		}

		for ( int32_t l = 0; l < 2; l++ )
			for ( int32_t i = 0; i < 16; i++ )
				work.differences [ l ] [ i ] [ 0 ] = work.differences [ l ] [ i ] [ 1 ] = 0;
	}

	decoder.dirties = 0;
	decoder.dirty_all = false;
	decoder.dirty_pcm = false;
}

bool media::avc_read_levels ( avc_decoder& decoder, base::bits_in& from, int32_t address, int32_t category, int32_t component, int32_t x, int32_t y, int32_t start, int32_t end, int32_t count, int32_t* levels, int32_t& total ) {
	avc_block& block = decoder.blocks [ address ];
	bool chroma = category == 3 || category == 4;
	int32_t array = decoder.sequence->separate ? 0 : decoder.sequence->chroma;
	bool wide = category == 5 || category == 9 || category == 13;
	int32_t index = chroma ? avc_chroma_index ( x / 4, y / 4 ) : avc_luma_index ( x / 4, y / 4 );

	total = 0;
	avc_mark_dirty ( decoder, levels, count );

	if ( !decoder.set->cabac ) {
		int32_t context = category == 3 ? ( array == 1 ? -1 : -2 ) : avc_total_context ( decoder, address, component, x / 4, y / 4, chroma );

		total = avc_cavlc_block ( from, context, start, end, count, levels );

		return !from.failed;
	}

	int32_t increment = wide && array != 3 ? -1 : avc_flag_increment ( decoder, address, category, component, x, y, chroma );
	bool coded = avc_cabac_residual ( decoder.cabac, category, increment, block.field, array == 1 ? 1 : 2, start, end, count, levels );
	int32_t position = category == 0 || category == 3 || category == 6 || category == 10 ? 16 + component : component == 0 ? index : component == 1 ? 19 + index : 35 + index;

	for ( int32_t i = 0; i < count; i++ )
		total += levels [ i ] != 0 ? 1 : 0;

	for ( int32_t k = 0; k < ( wide ? 4 : 1 ); k++ )
		if ( coded )
			block.coded |= 1ull << ( position + k );

	return true;
}

bool media::avc_read_luma ( avc_decoder& decoder, base::bits_in& from, int32_t address, int32_t component ) {
	avc_block& block = decoder.blocks [ address ];
	avc_residual& work = decoder.work;
	int32_t base_category = component * 4 + ( component > 0 ? 2 : 0 );
	int32_t total = 0;

	if ( block.kind == 2 ) {
		if ( !avc_read_levels ( decoder, from, address, base_category, component, 0, 0, 0, 15, 16, work.dc [ component ], total ) )
			return false;

		work.has_dc [ component ] = true;
	}

	for ( int32_t i8 = 0; i8 < 4; i8++ ) {
		bool present = ( block.cbp >> i8 & 1 ) != 0;
		int32_t x8 = ( i8 & 1 ) * 8;
		int32_t y8 = ( i8 >> 1 ) * 8;

		if ( block.wide && decoder.set->cabac ) {
			if ( !present )
				continue;

			if ( !avc_read_levels ( decoder, from, address, component == 0 ? 5 : base_category + 3, component, x8, y8, 0, 63, 64, work.wide [ component ] [ i8 ], total ) )
				return false;

			for ( int32_t k = 0; k < 4; k++ )
				block.counts [ component ] [ i8 * 4 + k ] = static_cast < uint8_t > ( total );

			continue;
		}

		if ( block.wide )
			avc_mark_dirty ( decoder, work.wide [ component ] [ i8 ], 64 );

		for ( int32_t i4 = 0; i4 < 4; i4++ ) {
			int32_t index = i8 * 4 + i4;
			int32_t x = avc_block_x [ index ] * 4;
			int32_t y = avc_block_y [ index ] * 4;

			if ( present ) {
				if ( block.kind == 2 ) {
					if ( !avc_read_levels ( decoder, from, address, base_category + 1, component, x, y, 0, 14, 15, work.ac [ component ] [ index ], total ) )
						return false;
				} else if ( !avc_read_levels ( decoder, from, address, base_category + 2, component, x, y, 0, 15, 16, work.ac [ component ] [ index ], total ) ) {
					return false;
				}

				block.counts [ component ] [ index ] = static_cast < uint8_t > ( total );
			}

			if ( block.wide )
				for ( int32_t k = 0; k < 16; k++ )
					work.wide [ component ] [ i8 ] [ 4 * k + i4 ] = work.ac [ component ] [ index ] [ k ];
		}
	}

	return true;
}

bool media::avc_read_residual ( avc_decoder& decoder, base::bits_in& from, int32_t address ) {
	avc_block& block = decoder.blocks [ address ];
	avc_residual& work = decoder.work;
	int32_t array = decoder.sequence->separate ? 0 : decoder.sequence->chroma;
	int32_t chroma_cbp = block.cbp >> 4;
	int32_t total = 0;

	if ( !avc_read_luma ( decoder, from, address, 0 ) )
		return false;

	if ( array == 3 )
		return avc_read_luma ( decoder, from, address, 1 ) && avc_read_luma ( decoder, from, address, 2 );

	if ( array == 0 )
		return true;

	int32_t groups = array == 1 ? 1 : 2;

	for ( int32_t c = 1; c < 3; c++ ) {
		if ( ( chroma_cbp & 3 ) == 0 )
			continue;

		if ( !avc_read_levels ( decoder, from, address, 3, c, 0, 0, 0, 4 * groups - 1, 4 * groups, work.dc [ c ], total ) )
			return false;

		work.has_dc [ c ] = true;
	}

	for ( int32_t c = 1; c < 3 && ( chroma_cbp & 2 ) != 0; c++ ) {
		for ( int32_t i8 = 0; i8 < groups; i8++ ) {
			for ( int32_t i4 = 0; i4 < 4; i4++ ) {
				int32_t index = i8 * 4 + i4;
				int32_t x4 = i4 & 1;
				int32_t y4 = i8 * 2 + ( i4 >> 1 );

				if ( !avc_read_levels ( decoder, from, address, 4, c, x4 * 4, y4 * 4, 0, 14, 15, work.ac [ c ] [ index ], total ) )
					return false;

				block.counts [ c ] [ index ] = static_cast < uint8_t > ( total );
			}
		}
	}

	return true;
}

int32_t media::avc_intra_prediction ( avc_decoder& decoder, int32_t address, int32_t x4, int32_t y4 ) {
	int32_t modes [ 2 ] = { };

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, x4 * 4 - ( side == 0 ? 1 : 0 ), y4 * 4 - ( side == 1 ? 1 : 0 ), 16, 16, nx, ny );

		if ( neighbor < 0 )
			return 2;

		const avc_block& block = decoder.blocks [ neighbor ];

		if ( !block.intra && decoder.set->constrained )
			return 2;

		modes [ side ] = block.kind == 0 || block.kind == 1 ? block.modes [ avc_luma_index ( nx / 4, ny / 4 ) ] : 2;
	}

	return base::least ( modes [ 0 ], modes [ 1 ] );
}

bool media::avc_read_intra ( avc_decoder& decoder, base::bits_in& from, int32_t address, bool wide ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t array = decoder.sequence->separate ? 0 : decoder.sequence->chroma;

	for ( int32_t i = 0; i < ( block.kind == 2 ? 0 : wide ? 4 : 16 ); i++ ) {
		int32_t x4 = wide ? ( i & 1 ) * 2 : avc_block_x [ i ];
		int32_t y4 = wide ? ( i >> 1 ) * 2 : avc_block_y [ i ];
		int32_t remaining = -1;

		if ( decoder.set->cabac ) {
			remaining = avc_cabac_intra_mode ( decoder.cabac );
		} else if ( !base::bits_take ( from, 1 ) ) {
			remaining = static_cast < int32_t > ( base::bits_take ( from, 3 ) );
		}

		int32_t predicted = avc_intra_prediction ( decoder, address, x4, y4 );
		int32_t mode = remaining < 0 ? predicted : remaining < predicted ? remaining : remaining + 1;

		if ( wide ) {
			for ( int32_t k = 0; k < 4; k++ )
				block.modes [ i * 4 + k ] = static_cast < int8_t > ( mode );
		} else {
			block.modes [ i ] = static_cast < int8_t > ( mode );
		}
	}

	if ( array == 1 || array == 2 ) {
		if ( decoder.set->cabac ) {
			block.chroma_mode = avc_cabac_chroma_mode ( decoder.cabac, avc_chroma_mode_increment ( decoder, address ) );
		} else {
			block.chroma_mode = static_cast < int32_t > ( avc_ue ( from ) );
		}
	}

	return block.chroma_mode <= 3 && !from.failed;
}

int32_t media::avc_reference_increment ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t x4, int32_t y4 ) {
	int32_t increment = 0;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, x4 * 4 - ( side == 0 ? 1 : 0 ), y4 * 4 - ( side == 1 ? 1 : 0 ), 16, 16, nx, ny );

		if ( neighbor < 0 )
			continue;

		const avc_block& block = decoder.blocks [ neighbor ];
		int32_t part = ( ny / 8 ) * 2 + nx / 8;

		if ( block.intra || block.skip || block.direct16 || block.direct8 [ part ] )
			continue;

		bool shrink = decoder.mbaff && !decoder.blocks [ address ].field && block.field;

		if ( block.refs [ list ] [ part ] > ( shrink ? 1 : 0 ) )
			increment += 1 << side;
	}

	return increment;
}

int32_t media::avc_difference_sum ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t x4, int32_t y4, int32_t component ) {
	int32_t sum = 0;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, x4 * 4 - ( side == 0 ? 1 : 0 ), y4 * 4 - ( side == 1 ? 1 : 0 ), 16, 16, nx, ny );

		if ( neighbor < 0 )
			continue;

		int32_t value = decoder.blocks [ neighbor ].differences [ list ] [ avc_luma_index ( nx / 4, ny / 4 ) ] [ component ];

		if ( component == 1 && decoder.mbaff && decoder.blocks [ address ].field != decoder.blocks [ neighbor ].field )
			value = decoder.blocks [ address ].field ? value >> 1 : value * 2;

		sum += value;
	}

	return sum;
}

bool media::avc_read_inter ( avc_decoder& decoder, base::bits_in& from, int32_t address, int32_t type ) {
	avc_block& block = decoder.blocks [ address ];
	avc_residual& work = decoder.work;
	bool bipredictive = decoder.head.kind == 1;
	bool split = bipredictive ? type == 22 : type >= 3;
	int32_t shapes [ 4 ] [ 4 ] = { };
	int32_t uses [ 4 ] = { };
	int32_t count = 0;

	if ( split ) {
		for ( int32_t i = 0; i < 4; i++ ) {
			if ( decoder.set->cabac )
				work.subs [ i ] = bipredictive ? avc_cabac_b_sub ( decoder.cabac ) : avc_cabac_p_sub ( decoder.cabac );
			else
				work.subs [ i ] = static_cast < int32_t > ( avc_ue ( from ) );

			if ( work.subs [ i ] > ( bipredictive ? 12 : 3 ) )
				return false;
		}

		for ( int32_t i = 0; i < 4; i++ ) {
			bool direct = bipredictive && work.subs [ i ] == 0;

			block.direct8 [ i ] = direct;

			if ( direct )
				avc_direct_motion ( decoder, address, i );

			uses [ i ] = bipredictive ? avc_b_subs [ work.subs [ i ] ] [ 0 ] : 1;
		}

		count = 4;
	} else {
		int32_t parts = bipredictive ? ( type <= 3 ? 1 : 2 ) : ( type == 0 ? 1 : 2 );
		bool across = bipredictive ? type <= 3 || type % 2 == 0 : type != 2;

		for ( int32_t p = 0; p < parts; p++ ) {
			shapes [ p ] [ 0 ] = parts == 1 ? 0 : across ? 0 : p * 2;
			shapes [ p ] [ 1 ] = parts == 1 ? 0 : across ? p * 2 : 0;
			shapes [ p ] [ 2 ] = parts == 1 || across ? 4 : 2;
			shapes [ p ] [ 3 ] = parts == 1 || !across ? 4 : 2;
			uses [ p ] = bipredictive ? avc_b_parts [ type ] [ p ] : 1;
		}

		count = parts;
	}

	for ( int32_t list = 0; list < 2; list++ ) {
		for ( int32_t p = 0; p < count; p++ ) {
			int32_t x4 = split ? ( p & 1 ) * 2 : shapes [ p ] [ 0 ];
			int32_t y4 = split ? ( p >> 1 ) * 2 : shapes [ p ] [ 1 ];
			int32_t w4 = split ? 2 : shapes [ p ] [ 2 ];
			int32_t h4 = split ? 2 : shapes [ p ] [ 3 ];
			int32_t reference = -1;

			if ( split && block.direct8 [ p ] )
				continue;

			if ( ( uses [ p ] >> list & 1 ) != 0 ) {
				int32_t limit = decoder.head.active [ list ] * ( decoder.mbaff && block.field ? 2 : 1 );

				reference = 0;

				if ( limit > 1 && !( !bipredictive && type == 4 ) ) {
					if ( decoder.set->cabac )
						reference = avc_cabac_reference ( decoder.cabac, avc_reference_increment ( decoder, address, list, x4, y4 ) );
					else
						reference = avc_te ( from, limit - 1 );
				}

				if ( reference >= limit )
					return false;
			}

			work.refs [ list ] [ p ] = reference;

			for ( int32_t y = 0; y < h4; y += 2 )
				for ( int32_t x = 0; x < w4; x += 2 )
					block.refs [ list ] [ ( ( y4 + y ) >> 1 ) * 2 + ( ( x4 + x ) >> 1 ) ] = static_cast < int8_t > ( reference );
		}
	}

	for ( int32_t list = 0; list < 2; list++ ) {
		for ( int32_t p = 0; p < count; p++ ) {
			if ( ( uses [ p ] >> list & 1 ) == 0 || ( split && block.direct8 [ p ] ) )
				continue;

			int32_t pieces = 1;
			int32_t piece_w = split ? 2 : shapes [ p ] [ 2 ];
			int32_t piece_h = split ? 2 : shapes [ p ] [ 3 ];

			if ( split ) {
				int32_t shape = bipredictive ? avc_b_subs [ work.subs [ p ] ] [ 1 ] : work.subs [ p ];

				pieces = shape == 0 ? 1 : shape == 3 ? 4 : 2;
				piece_w = shape == 0 || shape == 1 ? 2 : 1;
				piece_h = shape == 0 || shape == 2 ? 2 : 1;
			}

			for ( int32_t k = 0; k < pieces; k++ ) {
				int32_t x4 = split ? ( p & 1 ) * 2 + ( piece_w == 1 ? k & 1 : 0 ) : shapes [ p ] [ 0 ];
				int32_t y4 = split ? ( p >> 1 ) * 2 + ( piece_h == 1 ? ( piece_w == 1 ? k >> 1 : k ) : 0 ) : shapes [ p ] [ 1 ];
				int32_t mvd [ 2 ] = { };

				for ( int32_t c = 0; c < 2; c++ ) {
					if ( decoder.set->cabac )
						mvd [ c ] = avc_cabac_difference ( decoder.cabac, c == 0 ? 40 : 47, avc_difference_sum ( decoder, address, list, x4, y4, c ) );
					else
						mvd [ c ] = avc_se ( from );
				}

				int32_t px = 0;
				int32_t py = 0;

				avc_predict_vector ( decoder, address, list, work.refs [ list ] [ p ], x4, y4, piece_w, piece_h, px, py );
				avc_store_motion ( block, list, x4, y4, piece_w, piece_h, work.refs [ list ] [ p ], px + mvd [ 0 ], py + mvd [ 1 ] );

				for ( int32_t y = 0; y < piece_h; y++ ) {
					for ( int32_t x = 0; x < piece_w; x++ ) {
						int32_t index = avc_luma_index ( x4 + x, y4 + y );

						block.differences [ list ] [ index ] [ 0 ] = static_cast < uint8_t > ( base::least ( mvd [ 0 ] < 0 ? -mvd [ 0 ] : mvd [ 0 ], 255 ) );
						block.differences [ list ] [ index ] [ 1 ] = static_cast < uint8_t > ( base::least ( mvd [ 1 ] < 0 ? -mvd [ 1 ] : mvd [ 1 ], 255 ) );
					}
				}
			}
		}
	}

	return !from.failed;
}

int32_t media::avc_cbp_increment ( const avc_decoder& decoder, int32_t address, int32_t b8, int32_t luma ) {
	int32_t increment = 0;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, ( b8 & 1 ) * 8 - ( side == 0 ? 1 : 0 ), ( b8 >> 1 ) * 8 - ( side == 1 ? 1 : 0 ), 16, 16, nx, ny );
		int32_t condition = 0;

		if ( neighbor == address ) {
			condition = ( luma >> ( ( ny / 8 ) * 2 + nx / 8 ) & 1 ) != 0 ? 0 : 1;
		} else if ( neighbor >= 0 && !decoder.blocks [ neighbor ].pcm ) {
			const avc_block& other = decoder.blocks [ neighbor ];

			condition = !other.skip && ( other.cbp >> ( ( ny / 8 ) * 2 + nx / 8 ) & 1 ) != 0 ? 0 : 1;
		}

		increment += condition << side;
	}

	return increment;
}

void media::avc_cbp_chroma_increments ( const avc_decoder& decoder, int32_t address, int32_t* increments ) {
	increments [ 0 ] = 0;
	increments [ 1 ] = 0;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

		if ( neighbor < 0 )
			continue;

		const avc_block& other = decoder.blocks [ neighbor ];

		if ( other.pcm || ( !other.skip && ( other.cbp >> 4 ) != 0 ) )
			increments [ 0 ] += 1 << side;

		if ( other.pcm || ( !other.skip && ( other.cbp >> 4 ) == 2 ) )
			increments [ 1 ] += 1 << side;
	}
}

int32_t media::avc_chroma_mode_increment ( const avc_decoder& decoder, int32_t address ) {
	int32_t increment = 0;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

		if ( neighbor >= 0 && decoder.blocks [ neighbor ].intra && !decoder.blocks [ neighbor ].pcm && decoder.blocks [ neighbor ].chroma_mode != 0 )
			increment++;
	}

	return increment;
}

int32_t media::avc_type_increment ( const avc_decoder& decoder, int32_t address ) {
	int32_t increment = 0;
	int32_t kind = decoder.head.kind;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

		if ( neighbor < 0 )
			continue;

		const avc_block& other = decoder.blocks [ neighbor ];

		if ( kind == 2 ? other.kind != 0 && other.kind != 1 : kind == 1 ? !other.skip && !other.direct16 : false )
			increment += 1;
	}

	return increment;
}

int32_t media::avc_qp_increment ( const avc_decoder& decoder ) {
	if ( decoder.previous_address < 0 || decoder.last_qp_delta == 0 )
		return 0;

	const avc_block& previous = decoder.blocks [ decoder.previous_address ];

	return !previous.skip && !previous.pcm && ( previous.kind == 2 || previous.cbp != 0 ) ? 1 : 0;
}

int32_t media::avc_read_cbp ( avc_decoder& decoder, base::bits_in& from, int32_t address, bool intra ) {
	avc_block& block = decoder.blocks [ address ];
	int32_t array = decoder.sequence->separate ? 0 : decoder.sequence->chroma;

	if ( !decoder.set->cabac ) {
		uint32_t code = avc_ue ( from );

		if ( array == 0 || array == 3 )
			return code < 16 ? ( intra ? avc_cbp_mono_intra [ code ] : avc_cbp_mono_inter [ code ] ) : -1;

		return code < 48 ? ( intra ? avc_cbp_intra [ code ] : avc_cbp_inter [ code ] ) : -1;
	}

	int32_t luma = 0;

	for ( int32_t b8 = 0; b8 < 4; b8++ )
		luma |= static_cast < int32_t > ( avc_decision ( decoder.cabac, 73 + avc_cbp_increment ( decoder, address, b8, luma ) ) ) << b8;

	int32_t chroma = 0;

	if ( array == 1 || array == 2 ) {
		int32_t increments [ 2 ] = { };

		avc_cbp_chroma_increments ( decoder, address, increments );

		if ( avc_decision ( decoder.cabac, 77 + increments [ 0 ] ) )
			chroma = 1 + static_cast < int32_t > ( avc_decision ( decoder.cabac, 77 + 4 + increments [ 1 ] ) );
	}

	block.cbp = luma | chroma << 4;

	return block.cbp;
}

void media::avc_set_qp ( avc_decoder& decoder, avc_block& block ) {
	int32_t shift = 6 * ( decoder.sequence->chroma_depth - 8 );

	block.qp = decoder.qp;

	for ( int32_t c = 0; c < 2; c++ ) {
		int32_t index = base::clamp ( decoder.qp + decoder.set->chroma_offset [ c ], -shift, 51 );

		block.chroma_qp [ c ] = index < 0 ? index : avc_chroma_qp [ index ];
	}
}

bool media::avc_read_macroblock ( avc_decoder& decoder, base::bits_in& from, int32_t address, bool skipped ) {
	avc_block& block = decoder.blocks [ address ];
	avc_residual& work = decoder.work;
	int32_t array = decoder.sequence->separate ? 0 : decoder.sequence->chroma;
	int32_t kind = decoder.head.kind;

	bool field = block.field;

	block = avc_block { };
	block.slice = decoder.slice_index;
	block.field = decoder.field_picture || ( decoder.mbaff && field );
	avc_residual_clear ( decoder );

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t i = 0; i < 4; i++ )
			block.refs [ list ] [ i ] = -1;

	for ( int32_t i = 0; i < 16; i++ )
		block.modes [ i ] = 2;

	if ( skipped ) {
		block.skip = true;
		block.kind = kind == 1 ? 5 : 4;
		avc_set_qp ( decoder, block );
		decoder.last_qp_delta = 0;

		if ( kind == 1 ) {
			block.direct16 = true;
			avc_direct_motion ( decoder, address, -1 );
		} else {
			avc_skip_motion ( decoder, address );
		}

		return true;
	}

	int32_t type = 0;

	if ( decoder.set->cabac ) {
		int32_t increment = avc_type_increment ( decoder, address );

		type = kind == 2 ? avc_cabac_intra_type ( decoder.cabac, 3, increment ) : kind == 0 ? avc_cabac_p_type ( decoder.cabac ) : avc_cabac_b_type ( decoder.cabac, increment );
	} else {
		type = static_cast < int32_t > ( avc_ue ( from ) );
	}

	bool si_type = decoder.head.si && type == 0;
	int32_t intra_type = kind == 2 ? ( decoder.head.si ? base::most ( type - 1, 0 ) : type ) : kind == 0 ? type - 5 : type - 23;

	block.si = si_type;
	work.mb_type = type;

	if ( intra_type > 25 || from.failed )
		return false;

	if ( intra_type >= 0 ) {
		block.intra = true;

		if ( intra_type == 25 ) {
			block.pcm = true;
			block.kind = 3;
			block.qp = 0;
			block.coded = ~0ull;

			for ( int32_t c = 0; c < 3; c++ )
				for ( int32_t i = 0; i < 16; i++ )
					block.counts [ c ] [ i ] = 16;

			base::bits_in& source = decoder.partitioned ? decoder.partition_readers [ 0 ] : from;
			int64_t at = decoder.set->cabac ? decoder.cabac.at : source.at;
			const uint8_t* data = decoder.set->cabac ? decoder.cabac.data : source.data;
			int64_t size = decoder.set->cabac ? decoder.cabac.size : source.size;
			base::bits_in samples;

			samples.data = data;
			samples.size = size;
			samples.at = ( at + 7 ) & ~static_cast < int64_t > ( 7 );
			decoder.dirty_pcm = true;

			for ( int32_t i = 0; i < 256; i++ )
				work.pcm [ 0 ] [ i ] = static_cast < uint16_t > ( base::bits_take ( samples, decoder.sequence->depth ) );

			int32_t chroma_count = array == 0 ? 0 : avc_chroma_width ( decoder ) * avc_chroma_height ( decoder );

			for ( int32_t c = 1; c < 3; c++ )
				for ( int32_t i = 0; i < chroma_count; i++ )
					work.pcm [ c ] [ i ] = static_cast < uint16_t > ( base::bits_take ( samples, decoder.sequence->chroma_depth ) );

			if ( decoder.set->cabac )
				avc_cabac_start ( decoder.cabac, data, size, samples.at );
			else
				source.at = samples.at;

			decoder.last_qp_delta = 0;

			for ( int32_t c = 0; c < 2; c++ ) {
				int32_t shift = 6 * ( decoder.sequence->chroma_depth - 8 );
				int32_t index = base::clamp ( decoder.set->chroma_offset [ c ], -shift, 51 );

				block.chroma_qp [ c ] = index < 0 ? index : avc_chroma_qp [ index ];
			}

			return !samples.failed;
		}

		if ( intra_type == 0 ) {
			bool wide = false;

			if ( decoder.set->transform8 && !si_type ) {
				if ( decoder.set->cabac ) {
					int32_t increment = 0;

					for ( int32_t side = 0; side < 2; side++ ) {
						int32_t nx = 0;
						int32_t ny = 0;
						int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

						if ( neighbor >= 0 && decoder.blocks [ neighbor ].wide )
							increment++;
					}

					wide = avc_decision ( decoder.cabac, 399 + increment ) != 0;
				} else {
					wide = base::bits_take ( from, 1 ) != 0;
				}
			}

			block.wide = wide;
			block.kind = wide ? 1 : 0;

			if ( !avc_read_intra ( decoder, from, address, wide ) )
				return false;
		} else {
			block.kind = 2;
			work.i16_mode = ( intra_type - 1 ) % 4;
			block.cbp = ( ( ( intra_type - 1 ) / 4 ) % 3 ) << 4 | ( intra_type >= 13 ? 15 : 0 );

			if ( !avc_read_intra ( decoder, from, address, false ) )
				return false;

			for ( int32_t i = 0; i < 16; i++ )
				block.modes [ i ] = 2;
		}
	} else {
		block.kind = kind == 1 ? 5 : 4;

		if ( kind == 1 && type == 0 ) {
			block.direct16 = true;
			avc_direct_motion ( decoder, address, -1 );
		} else if ( !avc_read_inter ( decoder, from, address, type ) ) {
			return false;
		}
	}

	if ( block.kind != 2 ) {
		int32_t cbp = avc_read_cbp ( decoder, from, address, block.intra );

		if ( cbp < 0 )
			return false;

		block.cbp = cbp;

		bool small = false;

		for ( int32_t i = 0; i < 4 && ( kind == 1 ? type == 22 : kind == 0 && type >= 3 ) && !block.intra; i++ ) {
			int32_t shape = kind == 1 ? ( work.subs [ i ] == 0 ? ( decoder.sequence->direct8 ? 0 : 3 ) : avc_b_subs [ work.subs [ i ] ] [ 1 ] ) : work.subs [ i ];

			small = small || shape != 0;
		}

		if ( ( cbp & 15 ) != 0 && decoder.set->transform8 && !block.intra && !small && ( !block.direct16 || decoder.sequence->direct8 ) ) {
			if ( decoder.set->cabac ) {
				int32_t increment = 0;

				for ( int32_t side = 0; side < 2; side++ ) {
					int32_t nx = 0;
					int32_t ny = 0;
					int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

					if ( neighbor >= 0 && decoder.blocks [ neighbor ].wide )
						increment++;
				}

				block.wide = avc_decision ( decoder.cabac, 399 + increment ) != 0;
			} else {
				block.wide = base::bits_take ( from, 1 ) != 0;
			}
		}
	}

	if ( block.cbp != 0 || block.kind == 2 ) {
		int32_t delta = 0;
		int32_t shift = 6 * ( decoder.sequence->depth - 8 );

		if ( decoder.set->cabac ) {
			delta = avc_cabac_qp_delta ( decoder.cabac, avc_qp_increment ( decoder ) );
		} else {
			delta = avc_se ( from );
		}

		if ( delta < -( 26 + shift / 2 ) || delta > 25 + shift / 2 )
			return false;

		decoder.last_qp_delta = delta;
		decoder.qp = ( ( decoder.qp + delta + 52 + 2 * shift ) % ( 52 + shift ) ) - shift;
		avc_set_qp ( decoder, block );

		if ( !decoder.partitioned )
			return avc_read_residual ( decoder, from, address );

		int32_t part = block.intra ? 0 : 1;

		return !decoder.partition_present [ part ] || avc_read_residual ( decoder, decoder.partition_readers [ part ], address );
	}

	decoder.last_qp_delta = 0;
	avc_set_qp ( decoder, block );

	return true;
}