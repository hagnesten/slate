#include "media/video/avc/avc_decode/avc_decode.h"
#include "media/video/avc/avc_reader/avc_reader.h"
#include "media/video/avc/avc_params/avc_params.h"
#include "media/video/avc/avc_header/avc_header.h"
#include "media/video/avc/avc_cabac/avc_cabac.h"
#include "media/video/avc/avc_macroblock/avc_macroblock.h"
#include "media/video/avc/avc_build/avc_build.h"
#include "media/video/avc/avc_frames/avc_frames.h"
#include "media/video/avc/avc_marking/avc_marking.h"
#include "media/video/avc/avc_lists/avc_lists.h"
#include "media/video/avc/avc_groups/avc_groups.h"
#include "media/video/avc/avc_planes/avc_planes.h"
#include "media/video/avc/avc_filter/avc_filter.h"
#include "media/video/avc/avc_batch/avc_batch.h"
#include "media/video/avc/avc_dxva/avc_dxva.h"
#include "host/vdec/vdec.h"
#include "base/math/math.h"
#include "host/threads/threads.h"

media::avc_players media::avc_players_now;

media::avc_quick_state media::avc_quick_now;

bool media::avc_setup ( avc_decoder& decoder, const uint8_t* config, int32_t size ) {
	if ( size < 7 || config [ 0 ] != 1 )
		return false;

	decoder.length_bytes = ( config [ 4 ] & 3 ) + 1;

	int32_t at = 5;

	for ( int32_t group = 0; group < 2 && at < size; group++ ) {
		int32_t count = group == 0 ? config [ at ] & 31 : config [ at ];

		at++;

		for ( int32_t i = 0; i < count; i++ ) {
			if ( at + 2 > size )
				return false;

			int32_t length = config [ at ] << 8 | config [ at + 1 ];

			at += 2;

			if ( at + length > size )
				return false;

			avc_unit ( decoder, config + at, length );
			at += length;
		}
	}

	return true;
}

bool media::avc_pairs_with ( const avc_decoder& decoder ) {
	if ( !decoder.field_picture || decoder.open_field < 0 || decoder.head.idr )
		return false;

	const avc_frame& first = decoder.store [ decoder.open_field ];

	return first.frame_num == decoder.head.frame_num && first.present == ( decoder.parity == 1 ? 1 : 2 ) && first.first_reference == ( decoder.head.reference != 0 );
}

void media::avc_start_picture ( avc_decoder& decoder ) {
	const avc_sequence& sequence = *decoder.sequence;

	decoder.width_mbs = sequence.width_mbs;
	decoder.height_mbs = sequence.height_mbs / ( decoder.field_picture ? 2 : 1 );
	decoder.second_field = avc_pairs_with ( decoder );

	int32_t slot = decoder.open_field;

	decoder.open_field = -1;

	if ( !decoder.second_field ) {
		if ( decoder.head.idr ) {
			avc_output ( decoder, true );

			for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
				avc_set_marks ( decoder.store [ i ], 0 );
		} else {
			avc_fill_gaps ( decoder );
		}

		slot = avc_slot ( decoder );
		avc_open_frame ( decoder, slot );
	}

	decoder.current = slot;
	decoder.store [ slot ].present |= decoder.field_picture ? 1 << decoder.parity : 3;
	avc_order ( decoder, decoder.store [ slot ] );

	for ( int32_t plane = sequence.separate ? 2 : 0; plane >= 0; plane-- ) {
		avc_select_plane ( decoder, plane );
		decoder.blocks.resize ( decoder.width_mbs * decoder.height_mbs );

		for ( avc_block& block : decoder.blocks )
			block.slice = -1;
	}

	decoder.slices.clear ( );
	decoder.hardware_stream.clear ( );
	decoder.hardware_slices.clear ( );
	decoder.hardware_intra = true;
}

void media::avc_take_partitions ( avc_decoder& decoder ) {
	if ( !decoder.partition_waiting )
		return;

	decoder.partition_waiting = false;
	decoder.partitioned = true;
	avc_slice ( decoder, decoder.partitions [ 0 ], 2, decoder.partition_reference );
	decoder.partitioned = false;
	decoder.partitions [ 1 ].clear ( );
	decoder.partitions [ 2 ].clear ( );
}

void media::avc_finish ( avc_decoder& decoder ) {
	avc_take_partitions ( decoder );

	if ( decoder.current < 0 )
		return;

	avc_frame& frame = decoder.store [ decoder.current ];

	if ( decoder.hardware && !decoder.hardware_failed && !frame.skipped )
		avc_dxva_submit ( decoder );

	for ( int32_t plane = decoder.sequence->separate ? 2 : 0; plane >= 0 && !frame.skipped && !decoder.hardware; plane-- ) {
		avc_select_plane ( decoder, plane );
		avc_filter_picture ( decoder );
	}

	avc_mark ( decoder );
	frame.waiting = true;
	frame.used = true;

	if ( decoder.field_picture && !decoder.second_field )
		decoder.open_field = decoder.current;

	if ( frame.mmco5 ) {
		avc_output ( decoder, true );

		int32_t lowest = !decoder.field_picture ? base::least ( frame.top, frame.bottom ) : decoder.parity == 0 ? frame.top : frame.bottom;

		frame.top -= lowest;
		frame.bottom -= lowest;
		frame.order = 0;
		frame.frame_num = 0;
		decoder.previous_order_msb = 0;
		decoder.previous_order_lsb = decoder.field_picture && decoder.parity == 1 ? 0 : frame.top;
		decoder.previous_frame_num = 0;
		decoder.previous_offset = 0;
	} else {
		decoder.previous_frame_num = decoder.head.frame_num;
		decoder.previous_offset = decoder.frame_num_offset;
	}

	if ( decoder.head.reference != 0 )
		decoder.previous_reference_frame_num = frame.mmco5 ? 0 : decoder.head.frame_num;

	decoder.current = -1;

	if ( decoder.sequence->reorder >= 0 ) {
		for ( int32_t guard = 0; guard < 32; guard++ ) {
			int32_t waiting = 0;

			for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
				waiting += decoder.store [ i ].used && decoder.store [ i ].waiting && i != decoder.open_field ? 1 : 0;

			if ( waiting <= decoder.sequence->reorder )
				break;

			avc_output ( decoder, false );
		}
	}
}

void media::avc_begin_slice ( avc_decoder& decoder, const avc_header& head ) {
	const avc_picture_set& set = decoder.sets [ head.set ];
	const avc_sequence& sequence = decoder.sequences [ set.sequence ];
	bool fresh = decoder.current < 0 || !decoder.have_previous || avc_new_picture ( head, decoder.previous_head, sequence );

	if ( fresh ) {
		avc_finish ( decoder );
		decoder.head = head;
		decoder.set = &set;
		decoder.sequence = &sequence;
		decoder.mbaff = sequence.adaptive && !head.field;
		decoder.field_picture = head.field;
		decoder.parity = head.bottom ? 1 : 0;
		avc_start_picture ( decoder );
	}

	decoder.head = head;
	decoder.set = &set;
	decoder.sequence = &sequence;
	decoder.previous_head = head;
	decoder.have_previous = true;

	avc_select_plane ( decoder, sequence.separate ? head.colour_plane : 0 );
	avc_activate ( decoder );
	avc_group_map ( decoder );
	avc_build_lists ( decoder );
	avc_modify_lists ( decoder );

	if ( head.kind == 1 && set.bipred == 2 )
		avc_implicit_weights ( decoder );

	avc_slice_record& record = decoder.slices.emplace ( );

	record.filter = head.filter;
	record.alpha = head.alpha;
	record.beta = head.beta;
	record.chroma_offset [ 0 ] = set.chroma_offset [ 0 ];
	record.chroma_offset [ 1 ] = set.chroma_offset [ 1 ];
	record.kind = head.kind;
	record.switched = head.sp || head.si;
	decoder.slice_index = decoder.slices.count ( ) - 1;
	decoder.qp = head.qp;
	decoder.last_qp_delta = 0;
	decoder.previous_address = -1;
}

bool media::avc_slice ( avc_decoder& decoder, const base::list < uint8_t >& rbsp, int32_t type, int32_t reference ) {
	bool fine = avc_slice_read ( decoder, rbsp, type, reference );

	avc_batch_flush ( decoder );
	avc_batch_now.on = false;

	return fine;
}

bool media::avc_slice_read ( avc_decoder& decoder, const base::list < uint8_t >& rbsp, int32_t type, int32_t reference ) {
	base::bits_in from;
	avc_header head;

	from.data = rbsp.data ( );
	from.size = rbsp.count ( );

	if ( !avc_read_header ( decoder, from, type, reference, head ) )
		return false;

	const avc_picture_set& set = decoder.sets [ head.set ];
	const avc_sequence& sequence = decoder.sequences [ set.sequence ];

	if ( head.field && sequence.frames_only )
		return false;

	if ( decoder.partitioned ) {
		avc_ue ( from );

		for ( int32_t k = 0; k < 2; k++ ) {
			base::bits_in& reader = decoder.partition_readers [ k ];

			reader = base::bits_in { };
			reader.data = decoder.partitions [ 1 + k ].data ( );
			reader.size = decoder.partitions [ 1 + k ].count ( );
			decoder.partition_present [ k ] = !decoder.partitions [ 1 + k ].empty ( );

			if ( !decoder.partition_present [ k ] )
				continue;

			avc_ue ( reader );

			if ( sequence.separate )
				base::bits_skip ( reader, 2 );

			if ( set.redundant )
				avc_ue ( reader );
		}
	}

	avc_begin_slice ( decoder, head );

	if ( decoder.skip_unseen && reference == 0 && !decoder.field_picture ) {
		decoder.store [ decoder.current ].skipped = true;

		return true;
	}

	if ( avc_dxva_begin ( decoder ) ) {
		avc_dxva_keep ( decoder, head.kind );

		return true;
	}

	avc_batch_begin ( decoder, head.kind < 3 && !decoder.head.sp );

	int32_t total = decoder.width_mbs * decoder.height_mbs;
	int32_t address = head.first * ( decoder.mbaff ? 2 : 1 );

	if ( address >= total )
		return false;

	if ( set.cabac ) {
		from.at = ( from.at + 7 ) & ~static_cast < int64_t > ( 7 );
		avc_cabac_start ( decoder.cabac, from.data, from.size, from.at );
		avc_cabac_contexts ( decoder.cabac, head.kind, head.init, head.qp );
	}

	bool more = true;
	bool field_read = false;
	int32_t early_skip = -1;

	while ( more && address < total ) {
		bool skipped = false;

		avc_enter_block ( decoder, address, field_read );

		if ( head.kind != 2 ) {
			if ( !set.cabac ) {
				uint32_t run = avc_ue ( from );

				for ( uint32_t r = 0; r < run && address < total; r++ ) {
					avc_enter_block ( decoder, address, field_read );

					if ( decoder.mbaff && address % 2 == 0 && r + 1 == run && avc_more ( from ) )
						avc_set_field ( decoder, address, base::bits_take ( from, 1 ) != 0, field_read );

					if ( !avc_read_macroblock ( decoder, from, address, true ) )
						return false;

					avc_batch_keep ( decoder, address );
					decoder.previous_address = address;
					address = avc_next_address ( decoder, address );
				}

				if ( run > 0 && !avc_more ( from ) )
					break;

				if ( address >= total )
					break;

				avc_enter_block ( decoder, address, field_read );
			} else {
				if ( early_skip >= 0 && address % 2 == 1 )
					skipped = early_skip != 0;
				else
					skipped = avc_decision ( decoder.cabac, ( head.kind == 0 ? 11 : 24 ) + avc_skip_increment ( decoder, address ) ) != 0;

				early_skip = -1;

				if ( decoder.mbaff && address % 2 == 0 && skipped ) {
					decoder.blocks [ address ].skip = true;
					decoder.blocks [ address + 1 ].slice = decoder.slice_index;
					early_skip = static_cast < int32_t > ( avc_decision ( decoder.cabac, ( head.kind == 0 ? 11 : 24 ) + avc_skip_increment ( decoder, address + 1 ) ) );

					if ( early_skip == 0 )
						avc_set_field ( decoder, address, avc_decision ( decoder.cabac, 70 + avc_field_increment ( decoder, address ) ) != 0, field_read );
				}
			}
		}

		if ( !skipped && decoder.mbaff && !field_read ) {
			bool field = set.cabac ? avc_decision ( decoder.cabac, 70 + avc_field_increment ( decoder, address ) ) != 0 : base::bits_take ( from, 1 ) != 0;

			avc_set_field ( decoder, address, field, field_read );
		}

		if ( !avc_read_macroblock ( decoder, from, address, skipped ) )
			return false;

		avc_batch_keep ( decoder, address );
		decoder.previous_address = address;

		if ( set.cabac )
			more = decoder.mbaff && address % 2 == 0 ? true : avc_terminate ( decoder.cabac ) == 0;
		else
			more = avc_more ( from );

		address = avc_next_address ( decoder, address );
	}

	return true;
}

void media::avc_enter_block ( avc_decoder& decoder, int32_t address, bool& field_read ) {
	bool fresh = decoder.blocks [ address ].slice != decoder.slice_index;

	decoder.blocks [ address ].slice = decoder.slice_index;

	if ( !decoder.mbaff )
		decoder.blocks [ address ].field = decoder.field_picture;

	if ( !decoder.mbaff || address % 2 != 0 || !fresh )
		return;

	bool field = avc_infer_field ( decoder, address );

	decoder.blocks [ address ].field = field;
	decoder.blocks [ address ].skip = false;
	decoder.blocks [ address + 1 ].field = field;
	field_read = false;
}

void media::avc_set_field ( avc_decoder& decoder, int32_t address, bool field, bool& field_read ) {
	int32_t top = address - address % 2;

	decoder.blocks [ top ].field = field;
	decoder.blocks [ top + 1 ].field = field;
	field_read = true;
}

int32_t media::avc_skip_increment ( const avc_decoder& decoder, int32_t address ) {
	int32_t increment = 0;

	for ( int32_t side = 0; side < 2; side++ ) {
		int32_t nx = 0;
		int32_t ny = 0;
		int32_t neighbor = avc_locate ( decoder, address, side == 0 ? -1 : 0, side == 1 ? -1 : 0, 16, 16, nx, ny );

		if ( neighbor >= 0 && !decoder.blocks [ neighbor ].skip )
			increment++;
	}

	return increment;
}

int32_t media::avc_field_increment ( const avc_decoder& decoder, int32_t address ) {
	int32_t top = address - address % 2;
	int32_t left = avc_pair_neighbor ( decoder, top, -1, 0 );
	int32_t above = avc_pair_neighbor ( decoder, top, 0, -1 );

	return ( left >= 0 && decoder.blocks [ left ].field ? 1 : 0 ) + ( above >= 0 && decoder.blocks [ above ].field ? 1 : 0 );
}

bool media::avc_unit ( avc_decoder& decoder, const uint8_t* unit, int32_t size ) {
	base::list < uint8_t > rbsp;

	if ( size < 1 )
		return false;

	int32_t type = unit [ 0 ] & 31;
	int32_t reference = unit [ 0 ] >> 5 & 3;

	avc_unescape ( unit + 1, size - 1, rbsp );

	base::bits_in from;

	from.data = rbsp.data ( );
	from.size = rbsp.count ( );

	if ( decoder.partition_waiting && type != 3 && type != 4 )
		avc_take_partitions ( decoder );

	if ( type == 2 ) {
		decoder.partitions [ 0 ] = static_cast < base::list < uint8_t >&& > ( rbsp );
		decoder.partitions [ 1 ].clear ( );
		decoder.partitions [ 2 ].clear ( );
		decoder.partition_reference = reference;
		decoder.partition_waiting = true;

		return true;
	}

	if ( type == 3 || type == 4 ) {
		if ( decoder.partition_waiting )
			decoder.partitions [ type - 2 ] = static_cast < base::list < uint8_t >&& > ( rbsp );

		return true;
	}

	if ( type == 7 )
		return avc_read_sequence ( decoder, from );

	if ( type == 8 )
		return avc_read_set ( decoder, from );

	if ( type == 1 || type == 5 ) {
		decoder.hardware_unit = unit;
		decoder.hardware_unit_size = size;

		bool fine = avc_slice ( decoder, rbsp, type, reference );

		decoder.hardware_unit = nullptr;
		decoder.hardware_unit_size = 0;

		return fine;
	}

	if ( type == 10 || type == 11 )
		avc_finish ( decoder );

	return true;
}

bool media::avc_sample ( avc_decoder& decoder, const uint8_t* data, int32_t size ) {
	bool fine = true;

	if ( decoder.length_bytes > 0 ) {
		for ( int32_t at = 0; at + decoder.length_bytes <= size; ) {
			int32_t length = 0;

			for ( int32_t i = 0; i < decoder.length_bytes; i++ )
				length = length << 8 | data [ at + i ];

			at += decoder.length_bytes;

			if ( length <= 0 || at + length > size )
				break;

			fine = avc_unit ( decoder, data + at, length ) && fine;
			at += length;
		}
	} else {
		int32_t start = -1;

		for ( int32_t i = 0; i + 2 < size; i++ ) {
			if ( data [ i ] == 0 && data [ i + 1 ] == 0 && data [ i + 2 ] == 1 ) {
				if ( start >= 0 ) {
					int32_t end = i;

					while ( end > start && data [ end - 1 ] == 0 )
						end--;

					fine = avc_unit ( decoder, data + start, end - start ) && fine;
				}

				start = i + 3;
				i += 2;
			}
		}

		if ( start >= 0 && start < size )
			fine = avc_unit ( decoder, data + start, size - start ) && fine;
	}

	if ( decoder.length_bytes > 0 )
		avc_finish ( decoder );

	return fine;
}

void media::avc_flush ( avc_decoder& decoder ) {
	avc_finish ( decoder );
	decoder.open_field = -1;
	avc_output ( decoder, true );
}

void media::avc_convert ( const avc_decoder& decoder, int32_t slot, picture& out ) {
	avc_convert_frame ( decoder, decoder.store [ slot ], out );
}

void media::avc_convert_frame ( const avc_decoder& decoder, const avc_frame& frame, picture& out ) {
	const avc_sequence& sequence = *decoder.sequence;
	int32_t format = sequence.separate ? 3 : sequence.chroma;
	int32_t unit_x = format == 1 || format == 2 ? 2 : 1;
	int32_t unit_y = ( format == 1 ? 2 : 1 ) * ( sequence.frames_only ? 1 : 2 );
	int32_t left = sequence.crop [ 0 ] * unit_x;
	int32_t top = sequence.crop [ 2 ] * unit_y;
	int32_t width = frame.width - ( sequence.crop [ 0 ] + sequence.crop [ 1 ] ) * unit_x;
	int32_t height = frame.height - ( sequence.crop [ 2 ] + sequence.crop [ 3 ] ) * unit_y;
	int32_t matrix = sequence.matrix == 2 ? ( frame.height >= 720 ? 1 : 6 ) : sequence.matrix;
	float kr = matrix == 5 || matrix == 6 ? 0.299f : matrix == 9 || matrix == 10 ? 0.2627f : 0.2126f;
	float kb = matrix == 5 || matrix == 6 ? 0.114f : matrix == 9 || matrix == 10 ? 0.0593f : 0.0722f;
	float kg = 1.0f - kr - kb;
	float unit = static_cast < float > ( 1 << ( sequence.depth - 8 ) );
	float chroma_unit = static_cast < float > ( 1 << ( sequence.chroma_depth - 8 ) );

	avc_convert_job job;

	out.width = base::most ( width, 1 );
	out.height = base::most ( height, 1 );
	out.rgba.resize ( out.width * out.height * 4 );
	job.frame = &frame;
	job.out = &out;
	job.left = left;
	job.top = top;
	job.format = format;
	job.full = sequence.full_range;
	job.kr = kr;
	job.kb = kb;
	job.kg = kg;
	job.unit = unit;
	job.chroma_unit = chroma_unit;
	host::share_rows ( avc_convert_rows, &job, out.height );
}

void media::avc_convert_rows ( void* context, int32_t first, int32_t last ) {
	avc_convert_job& job = *static_cast < avc_convert_job* > ( context );
	const avc_frame& frame = *job.frame;
	picture& out = *job.out;
	int32_t format = job.format;
	float kr = job.kr;
	float kb = job.kb;
	float kg = job.kg;

	for ( int32_t y = first; y < last; y++ ) {
		for ( int32_t x = 0; x < out.width; x++ ) {
			int32_t lx = x + job.left;
			int32_t ly = y + job.top;
			float luma = static_cast < float > ( frame.planes [ 0 ] [ ly * frame.width + lx ] ) / job.unit;
			float blue = 128.0f;
			float red = 128.0f;

			if ( format != 0 ) {
				int32_t cx = format == 3 ? lx : lx / 2;
				int32_t cy = format == 1 ? ly / 2 : ly;

				blue = static_cast < float > ( frame.planes [ 1 ] [ cy * frame.chroma_width + cx ] ) / job.chroma_unit;
				red = static_cast < float > ( frame.planes [ 2 ] [ cy * frame.chroma_width + cx ] ) / job.chroma_unit;
			}

			float l = job.full ? luma / 255.0f : ( luma - 16.0f ) / 219.0f;
			float pb = job.full ? ( blue - 128.0f ) / 255.0f : ( blue - 128.0f ) / 224.0f;
			float pr = job.full ? ( red - 128.0f ) / 255.0f : ( red - 128.0f ) / 224.0f;
			float r = l + 2.0f * ( 1.0f - kr ) * pr;
			float b = l + 2.0f * ( 1.0f - kb ) * pb;
			float g = ( l - kr * r - kb * b ) / kg;
			uint8_t* pixel = out.rgba.data ( ) + ( y * out.width + x ) * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( r * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( g * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( b * 255.0f + 0.5f, 0.0f, 255.0f ) );
			pixel [ 3 ] = 255;
		}
	}
}

bool media::avc_is_key ( const uint8_t* data, int32_t size, int32_t length_bytes ) {
	for ( int32_t at = 0; length_bytes > 0 && at + length_bytes < size; ) {
		int32_t length = 0;

		for ( int32_t i = 0; i < length_bytes; i++ )
			length = length << 8 | data [ at + i ];

		at += length_bytes;

		if ( length <= 0 || at + length > size )
			return false;

		if ( ( data [ at ] & 31 ) == 5 )
			return true;

		at += length;
	}

	return false;
}

media::avc_player& media::avc_player_for ( const film& from ) {
	avc_players& all = avc_players_now;

	all.clock++;

	for ( avc_player& each : all.players ) {
		if ( each.key == from.file.data ( ) && each.size == from.file.count ( ) ) {
			each.used = all.clock;

			return each;
		}
	}

	int32_t slot = -1;

	all.players.reserve ( 3 );

	if ( all.players.count ( ) < 3 ) {
		all.players.emplace ( );
		slot = all.players.count ( ) - 1;
	} else {
		slot = 0;

		for ( int32_t i = 1; i < all.players.count ( ); i++ )
			if ( all.players [ i ].used < all.players [ slot ].used )
				slot = i;
	}

	avc_player& made = all.players [ slot ];

	made = avc_player { };
	made.key = from.file.data ( );
	made.size = from.file.count ( );
	made.used = all.clock;
	made.keys.resize ( from.frames.count ( ) );

	for ( int8_t& key : made.keys )
		key = -1;

	made.shown.resize ( 8 );
	made.lane = slot;
	avc_setup ( made.decoder, from.setup.data ( ), from.setup.count ( ) );
	made.decoder.hardware_wanted = host::vdec_available ( );

	return made;
}

bool media::avc_shown_ready ( avc_player& player, int32_t place ) {
	avc_shown& shown = player.shown [ place ];

	if ( !shown.waiting )
		return true;

	shown.waiting = false;

	if ( shown.generation != host::vdec_now.generation || !player.decoder.sequence ) {
		shown.index = -1;

		return false;
	}

	avc_frame& scratch = player.scratch;

	scratch.width = shown.width;
	scratch.height = shown.height;
	scratch.chroma_width = shown.chroma_width;
	scratch.chroma_height = shown.chroma_height;
	scratch.planes [ 0 ].resize ( shown.width * shown.height );
	scratch.planes [ 1 ].resize ( shown.chroma_width * shown.chroma_height );
	scratch.planes [ 2 ].resize ( shown.chroma_width * shown.chroma_height );

	if ( !host::vdec_read_kept ( player.lane * host::vdec_lane + place, scratch.planes [ 0 ].data ( ), scratch.planes [ 1 ].data ( ), scratch.planes [ 2 ].data ( ), shown.width, shown.height ) ) {
		shown.index = -1;

		return false;
	}

	avc_shown_trim ( player, place );
	avc_shown_reuse ( player, shown );
	avc_convert_frame ( player.decoder, scratch, shown.image );
	shown.touched = ++player.clock;

	return true;
}

void media::avc_shown_trim ( avc_player& player, int32_t skip ) {
	for ( int32_t guard = 0; guard < player.shown.count ( ); guard++ ) {
		int32_t held = 0;
		int32_t oldest = -1;

		for ( int32_t i = 0; i < player.shown.count ( ); i++ ) {
			const avc_shown& each = player.shown [ i ];

			if ( i == skip || each.index < 0 || each.waiting || each.image.rgba.empty ( ) )
				continue;

			held++;

			if ( each.on_card && each.generation == host::vdec_now.generation && ( oldest < 0 || each.touched < player.shown [ oldest ].touched ) )
				oldest = i;
		}

		if ( held <= 5 || oldest < 0 )
			return;

		avc_shown_release ( player, player.shown [ oldest ] );
		player.shown [ oldest ].waiting = true;
	}
}

void media::avc_shown_release ( avc_player& player, avc_shown& shown ) {
	if ( shown.image.rgba.empty ( ) )
		return;

	if ( player.spares.count ( ) < 2 )
		player.spares.emplace ( ) = static_cast < picture&& > ( shown.image );

	shown.image = picture ( );
}

void media::avc_shown_reuse ( avc_player& player, avc_shown& shown ) {
	if ( !shown.image.rgba.empty ( ) || player.spares.empty ( ) )
		return;

	shown.image = static_cast < picture&& > ( player.spares [ player.spares.count ( ) - 1 ] );
	player.spares.pop ( );
}

void media::avc_shown_hand ( avc_player& player, avc_shown& from, picture& out ) {
	if ( !from.on_card || from.generation != host::vdec_now.generation ) {
		avc_shown_copy ( from, out );

		return;
	}

	picture spent = static_cast < picture&& > ( out );

	out = static_cast < picture&& > ( from.image );
	from.image = picture ( );
	from.waiting = true;

	if ( !spent.rgba.empty ( ) && player.spares.count ( ) < 2 )
		player.spares.emplace ( ) = static_cast < picture&& > ( spent );
}

void media::avc_shown_copy ( const avc_shown& from, picture& out ) {
	out.width = from.image.width;
	out.height = from.image.height;
	out.rgba.resize ( from.image.rgba.count ( ) );
	host::share_copy ( out.rgba.data ( ), from.image.rgba.data ( ), static_cast < size_t > ( from.image.rgba.count ( ) ) );
}

media::avc_shown& media::avc_place ( avc_player& player, int32_t slot, int32_t shown_index ) {
	avc_decoder& decoder = player.decoder;
	int32_t ring = player.shown_next;
	avc_shown& place = player.shown [ ring ];

	player.shown_next = ( player.shown_next + 1 ) % player.shown.count ( );
	place.index = shown_index;
	place.waiting = false;
	place.on_card = decoder.hardware && player.lane < 2 && ring < host::vdec_lane && host::vdec_keep ( slot, player.lane * host::vdec_lane + ring );

	if ( place.on_card ) {
		const avc_frame& kept = decoder.store [ slot ];

		place.generation = host::vdec_now.generation;
		place.width = kept.width;
		place.height = kept.height;
		place.chroma_width = kept.chroma_width;
		place.chroma_height = kept.chroma_height;
	}

	return place;
}

void media::avc_look_ahead ( avc_player& player, const film& from, int32_t until ) {
	avc_decoder& decoder = player.decoder;
	int32_t count = from.frames.count ( );

	if ( !decoder.hardware || decoder.hardware_failed || player.lane >= 2 || player.shown.count ( ) < host::vdec_lane )
		return;

	for ( int32_t guard = 0; guard < 16; guard++ ) {
		while ( player.ready_at < decoder.ready.count ( ) ) {
			int32_t slot = decoder.ready [ player.ready_at++ ];
			int32_t shown_index = player.next_display++;

			if ( decoder.store [ slot ].skipped )
				continue;

			avc_shown& place = avc_place ( player, slot, shown_index );

			if ( !place.on_card ) {
				place.index = -1;

				continue;
			}

			place.waiting = true;
			avc_shown_release ( player, place );
		}

		if ( player.next_display > until || player.next_sample >= count )
			return;

		avc_release ( decoder );
		player.ready_at = 0;

		const film_frame& frame = from.frames [ player.next_sample++ ];

		avc_sample ( decoder, from.file.data ( ) + frame.at, frame.size );

		if ( decoder.hardware_failed )
			return;
	}
}

bool media::avc_film_key ( avc_player& player, const film& from, int32_t key, picture& out ) {
	avc_decoder& decoder = player.decoder;
	const film_frame& frame = from.frames [ key ];

	avc_reset ( decoder );
	player.started = false;
	player.ready_at = 0;
	avc_sample ( decoder, from.file.data ( ) + frame.at, frame.size );
	avc_flush ( decoder );

	for ( int32_t slot : decoder.ready ) {
		if ( decoder.store [ slot ].skipped )
			continue;

		if ( decoder.hardware_failed || ( decoder.hardware && !avc_dxva_fetch ( decoder, slot ) ) )
			break;

		avc_convert ( decoder, slot, out );
		avc_reset ( decoder );

		return true;
	}

	avc_reset ( decoder );
	decoder.hardware_failed = false;

	return false;
}

bool media::avc_film_picture ( const film& from, int32_t index, picture& out ) {
	avc_player& player = avc_player_for ( from );
	int32_t count = from.frames.count ( );

	if ( index < 0 || index >= count )
		return false;

	for ( int32_t i = 0; i < player.shown.count ( ); i++ ) {
		if ( player.shown [ i ].index == index && avc_shown_ready ( player, i ) ) {
			player.shown [ i ].touched = ++player.clock;
			avc_shown_hand ( player, player.shown [ i ], out );

			if ( player.started && index >= player.next_display - 3 && index < player.next_display )
				avc_look_ahead ( player, from, index + 2 );

			return true;
		}
	}

	int32_t key = index;

	for ( ; key > 0; key-- ) {
		if ( player.keys [ key ] < 0 ) {
			const film_frame& frame = from.frames [ key ];

			player.keys [ key ] = avc_is_key ( from.file.data ( ) + frame.at, frame.size, player.decoder.length_bytes ) ? 1 : 0;
		}

		if ( player.keys [ key ] == 1 )
			break;
	}

	bool onward = player.started && index >= player.next_display && key <= player.next_sample;
	int32_t needed = onward ? index - player.next_display + 1 : index - key + 1;

	if ( avc_quick_now.wanted && needed > avc_quick_reach && avc_film_key ( player, from, key, out ) ) {
		avc_quick_now.rough = true;

		return true;
	}

	if ( !onward ) {
		avc_reset ( player.decoder );
		player.next_sample = key;
		player.next_display = key;
		player.ready_at = 0;
		player.started = true;
	}

	bool careful = false;

	for ( int32_t guard = 0; guard < count * 4 + 16; guard++ ) {
		avc_decoder& decoder = player.decoder;
		bool redo = false;

		if ( decoder.hardware && player.lane < 2 && player.shown.count ( ) < host::vdec_lane ) {
			player.shown.clear ( );
			player.shown.resize ( host::vdec_lane );
			player.shown_next = 0;
		}

		while ( player.ready_at < decoder.ready.count ( ) ) {
			int32_t slot = decoder.ready [ player.ready_at++ ];
			int32_t shown_index = player.next_display++;

			if ( decoder.store [ slot ].skipped && shown_index == index ) {
				redo = true;

				break;
			}

			if ( index - shown_index >= player.shown.count ( ) || decoder.store [ slot ].skipped )
				continue;

			int32_t ring = player.shown_next;
			avc_shown& place = avc_place ( player, slot, shown_index );

			if ( place.on_card && shown_index != index ) {
				place.waiting = true;
				avc_shown_release ( player, place );

				continue;
			}

			if ( decoder.hardware && !avc_dxva_fetch ( decoder, slot ) ) {
				place.index = -1;
				redo = true;

				break;
			}

			avc_shown_trim ( player, ring );
			avc_shown_reuse ( player, place );
			avc_convert ( decoder, slot, place.image );
			place.touched = ++player.clock;

			if ( place.index == index ) {
				avc_shown_hand ( player, place, out );
				avc_look_ahead ( player, from, index + 2 );

				return true;
			}
		}

		if ( redo || decoder.hardware_failed ) {
			careful = careful || !decoder.hardware_failed;

			if ( decoder.hardware_failed ) {
				decoder.hardware = false;
				decoder.hardware_wanted = false;
			}

			avc_reset ( decoder );
			player.next_sample = key;
			player.next_display = key;
			player.ready_at = 0;

			continue;
		}

		avc_release ( decoder );
		player.ready_at = 0;

		if ( player.next_sample < count ) {
			const film_frame& frame = from.frames [ player.next_sample++ ];

			decoder.skip_unseen = !careful && !decoder.hardware && index - player.next_display > 12;
			avc_sample ( decoder, from.file.data ( ) + frame.at, frame.size );
			decoder.skip_unseen = false;
		} else {
			avc_flush ( decoder );

			if ( decoder.ready.empty ( ) )
				return false;
		}
	}

	return false;
}