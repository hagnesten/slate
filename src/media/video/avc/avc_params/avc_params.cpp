#include "media/video/avc/avc_params/avc_params.h"
#include "media/video/avc/avc_reader/avc_reader.h"
#include "media/video/avc/avc_constants/avc_constants.h"

void media::avc_scaling_list ( base::bits_in& from, uint8_t* list, int32_t size, bool& use_default ) {
	int32_t last = 8;
	int32_t next = 8;

	use_default = false;

	for ( int32_t j = 0; j < size; j++ ) {
		if ( next != 0 ) {
			int32_t delta = avc_se ( from );

			next = ( last + delta + 256 ) % 256;
			use_default = j == 0 && next == 0;
		}

		list [ j ] = static_cast < uint8_t > ( next == 0 ? last : next );
		last = list [ j ];
	}
}

void media::avc_skip_hrd ( base::bits_in& from ) {
	uint32_t count = avc_ue ( from ) + 1;

	base::bits_skip ( from, 8 );

	for ( uint32_t i = 0; i < count && i < 32 && !from.failed; i++ ) {
		avc_ue ( from );
		avc_ue ( from );
		base::bits_skip ( from, 1 );
	}

	base::bits_skip ( from, 20 );
}

void media::avc_read_vui ( base::bits_in& from, avc_sequence& into ) {
	if ( base::bits_take ( from, 1 ) && base::bits_take ( from, 8 ) == 255 )
		base::bits_skip ( from, 32 );

	if ( base::bits_take ( from, 1 ) )
		base::bits_skip ( from, 1 );

	if ( base::bits_take ( from, 1 ) ) {
		base::bits_skip ( from, 3 );
		into.full_range = base::bits_take ( from, 1 ) != 0;

		if ( base::bits_take ( from, 1 ) ) {
			base::bits_skip ( from, 16 );
			into.matrix = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
		}
	}

	if ( base::bits_take ( from, 1 ) ) {
		avc_ue ( from );
		avc_ue ( from );
	}

	if ( base::bits_take ( from, 1 ) )
		base::bits_skip ( from, 65 );

	bool nal = base::bits_take ( from, 1 ) != 0;

	if ( nal )
		avc_skip_hrd ( from );

	bool vcl = base::bits_take ( from, 1 ) != 0;

	if ( vcl )
		avc_skip_hrd ( from );

	if ( nal || vcl )
		base::bits_skip ( from, 1 );

	base::bits_skip ( from, 1 );

	if ( base::bits_take ( from, 1 ) && !from.failed ) {
		base::bits_skip ( from, 1 );

		for ( int32_t i = 0; i < 4; i++ )
			avc_ue ( from );

		into.reorder = static_cast < int32_t > ( avc_ue ( from ) );
		avc_ue ( from );
	}
}

bool media::avc_read_sequence ( avc_decoder& decoder, base::bits_in& from ) {
	avc_sequence made;

	made.profile = static_cast < int32_t > ( base::bits_take ( from, 8 ) );
	base::bits_skip ( from, 8 );
	made.level = static_cast < int32_t > ( base::bits_take ( from, 8 ) );

	uint32_t id = avc_ue ( from );
	int32_t p = made.profile;

	if ( p == 100 || p == 110 || p == 122 || p == 244 || p == 44 || p == 83 || p == 86 || p == 118 || p == 128 || p == 138 || p == 139 || p == 134 || p == 135 ) {
		made.chroma = static_cast < int32_t > ( avc_ue ( from ) );

		if ( made.chroma == 3 )
			made.separate = base::bits_take ( from, 1 ) != 0;

		made.depth = 8 + static_cast < int32_t > ( avc_ue ( from ) );
		made.chroma_depth = 8 + static_cast < int32_t > ( avc_ue ( from ) );
		made.bypass = base::bits_take ( from, 1 ) != 0;
		made.scaling = base::bits_take ( from, 1 ) != 0;

		for ( int32_t i = 0; made.scaling && i < ( made.chroma != 3 ? 8 : 12 ); i++ ) {
			made.list_present [ i ] = base::bits_take ( from, 1 ) != 0;

			if ( made.list_present [ i ] )
				avc_scaling_list ( from, made.lists [ i ], i < 6 ? 16 : 64, made.list_default [ i ] );
		}
	}

	made.frame_bits = 4 + static_cast < int32_t > ( avc_ue ( from ) );
	made.order_type = static_cast < int32_t > ( avc_ue ( from ) );

	if ( made.order_type == 0 ) {
		made.order_bits = 4 + static_cast < int32_t > ( avc_ue ( from ) );
	} else if ( made.order_type == 1 ) {
		made.delta_zero = base::bits_take ( from, 1 ) != 0;
		made.non_reference_offset = avc_se ( from );
		made.field_offset = avc_se ( from );
		made.cycle = static_cast < int32_t > ( avc_ue ( from ) );

		for ( int32_t i = 0; i < made.cycle && i < 256; i++ )
			made.cycle_offsets [ i ] = avc_se ( from );
	}

	made.references = static_cast < int32_t > ( avc_ue ( from ) );
	made.gaps = base::bits_take ( from, 1 ) != 0;
	made.width_mbs = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
	made.map_height = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
	made.frames_only = base::bits_take ( from, 1 ) != 0;

	if ( !made.frames_only )
		made.adaptive = base::bits_take ( from, 1 ) != 0;

	made.direct8 = base::bits_take ( from, 1 ) != 0;
	made.height_mbs = made.map_height * ( made.frames_only ? 1 : 2 );

	if ( base::bits_take ( from, 1 ) )
		for ( int32_t i = 0; i < 4; i++ )
			made.crop [ i ] = static_cast < int32_t > ( avc_ue ( from ) );

	if ( base::bits_take ( from, 1 ) )
		avc_read_vui ( from, made );

	if ( id > 31 || made.chroma > 3 || made.depth > 14 || made.chroma_depth > 14 || made.width_mbs > 1024 || made.height_mbs > 1024 || made.frame_bits > 16 || made.order_bits > 16 || made.order_type > 2 || made.cycle > 255 )
		return false;

	made.present = true;
	decoder.sequences [ id ] = made;

	return true;
}

bool media::avc_read_set ( avc_decoder& decoder, base::bits_in& from ) {
	avc_picture_set made;
	uint32_t id = avc_ue ( from );

	made.sequence = static_cast < int32_t > ( avc_ue ( from ) );

	if ( id > 255 || made.sequence > 31 || !decoder.sequences [ made.sequence ].present )
		return false;

	const avc_sequence& sequence = decoder.sequences [ made.sequence ];

	made.cabac = base::bits_take ( from, 1 ) != 0;
	made.bottom_order = base::bits_take ( from, 1 ) != 0;
	made.groups = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

	if ( made.groups > 8 )
		return false;

	if ( made.groups > 1 ) {
		made.group_type = static_cast < int32_t > ( avc_ue ( from ) );

		if ( made.group_type == 0 ) {
			for ( int32_t i = 0; i < made.groups; i++ )
				made.run_lengths [ i ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		} else if ( made.group_type == 2 ) {
			for ( int32_t i = 0; i + 1 < made.groups; i++ ) {
				made.top_left [ i ] = static_cast < int32_t > ( avc_ue ( from ) );
				made.bottom_right [ i ] = static_cast < int32_t > ( avc_ue ( from ) );
			}
		} else if ( made.group_type >= 3 && made.group_type <= 5 ) {
			made.group_direction = base::bits_take ( from, 1 ) != 0;
			made.group_rate = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
		} else if ( made.group_type == 6 ) {
			int32_t units = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
			int32_t bits = 0;

			while ( ( 1 << bits ) < made.groups )
				bits++;

			if ( units > 139264 )
				return false;

			made.group_ids.resize ( units );

			for ( int32_t i = 0; i < units; i++ )
				made.group_ids [ i ] = static_cast < uint8_t > ( base::bits_take ( from, bits ) );
		} else if ( made.group_type != 1 ) {
			return false;
		}
	}

	made.references [ 0 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
	made.references [ 1 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
	made.weighted = base::bits_take ( from, 1 ) != 0;
	made.bipred = static_cast < int32_t > ( base::bits_take ( from, 2 ) );
	made.qp = 26 + avc_se ( from );
	made.qs = 26 + avc_se ( from );
	made.chroma_offset [ 0 ] = avc_se ( from );
	made.chroma_offset [ 1 ] = made.chroma_offset [ 0 ];
	made.deblock = base::bits_take ( from, 1 ) != 0;
	made.constrained = base::bits_take ( from, 1 ) != 0;
	made.redundant = base::bits_take ( from, 1 ) != 0;

	if ( avc_more ( from ) ) {
		made.transform8 = base::bits_take ( from, 1 ) != 0;
		made.scaling = base::bits_take ( from, 1 ) != 0;

		for ( int32_t i = 0; made.scaling && i < 6 + ( sequence.chroma != 3 ? 2 : 6 ) * ( made.transform8 ? 1 : 0 ); i++ ) {
			made.list_present [ i ] = base::bits_take ( from, 1 ) != 0;

			if ( made.list_present [ i ] )
				avc_scaling_list ( from, made.lists [ i ], i < 6 ? 16 : 64, made.list_default [ i ] );
		}

		made.chroma_offset [ 1 ] = avc_se ( from );
	}

	if ( made.references [ 0 ] > 32 || made.references [ 1 ] > 32 || from.failed )
		return false;

	made.present = true;
	decoder.sets [ id ] = made;

	return true;
}

void media::avc_resolve_lists ( const avc_sequence& sequence, const avc_picture_set& set, uint8_t lists [ 12 ] [ 64 ] ) {
	uint8_t base_lists [ 12 ] [ 64 ];

	for ( int32_t i = 0; i < 12; i++ ) {
		int32_t size = i < 6 ? 16 : 64;
		const uint8_t* fallback = nullptr;

		if ( !sequence.scaling ) {
			for ( int32_t k = 0; k < size; k++ )
				base_lists [ i ] [ k ] = 16;

			continue;
		}

		if ( sequence.list_present [ i ] && !sequence.list_default [ i ] ) {
			for ( int32_t k = 0; k < size; k++ )
				base_lists [ i ] [ k ] = sequence.lists [ i ] [ k ];

			continue;
		}

		bool first = i == 0 || i == 3 || i == 6 || i == 7;

		if ( sequence.list_present [ i ] || first )
			fallback = i < 6 ? avc_default4 [ i < 3 ? 0 : 1 ] : avc_default8 [ i % 2 == 0 ? 0 : 1 ];
		else
			fallback = base_lists [ i < 6 ? i - 1 : i - 2 ];

		for ( int32_t k = 0; k < size; k++ )
			base_lists [ i ] [ k ] = fallback [ k ];
	}

	for ( int32_t i = 0; i < 12; i++ ) {
		int32_t size = i < 6 ? 16 : 64;
		const uint8_t* chosen = base_lists [ i ];
		bool first = i == 0 || i == 3 || i == 6 || i == 7;

		if ( set.scaling ) {
			if ( set.list_present [ i ] )
				chosen = set.list_default [ i ] ? ( i < 6 ? avc_default4 [ i < 3 ? 0 : 1 ] : avc_default8 [ i % 2 == 0 ? 0 : 1 ] ) : set.lists [ i ];
			else if ( first )
				chosen = sequence.scaling ? base_lists [ i ] : ( i < 6 ? avc_default4 [ i < 3 ? 0 : 1 ] : avc_default8 [ i % 2 == 0 ? 0 : 1 ] );
			else
				chosen = lists [ i < 6 ? i - 1 : i - 2 ];
		}

		for ( int32_t k = 0; k < size; k++ )
			lists [ i ] [ k ] = chosen [ k ];
	}
}

void media::avc_activate ( avc_decoder& decoder ) {
	uint8_t lists [ 12 ] [ 64 ];

	avc_resolve_lists ( *decoder.sequence, *decoder.set, lists );

	for ( int32_t i = 0; i < 6; i++ ) {
		for ( int32_t m = 0; m < 6; m++ ) {
			for ( int32_t k = 0; k < 16; k++ ) {
				int32_t position = avc_scan4 [ 0 ] [ k ];
				int32_t x = position % 4;
				int32_t y = position / 4;
				int32_t kind = ( x % 2 == 0 && y % 2 == 0 ) ? 0 : ( x % 2 == 1 && y % 2 == 1 ) ? 1 : 2;

				decoder.scale4 [ i ] [ m ] [ position ] = static_cast < uint16_t > ( lists [ i ] [ k ] * avc_norm4 [ m ] [ kind ] );
			}

			for ( int32_t k = 0; k < 64; k++ ) {
				int32_t position = avc_scan8 [ 0 ] [ k ];
				int32_t x = position % 8;
				int32_t y = position / 8;
				int32_t kind = ( x % 4 == 0 && y % 4 == 0 ) ? 0 : ( x % 2 == 1 && y % 2 == 1 ) ? 1 : ( x % 4 == 2 && y % 4 == 2 ) ? 2 : ( ( x % 4 == 0 && y % 2 == 1 ) || ( x % 2 == 1 && y % 4 == 0 ) ) ? 3 : ( ( x % 4 == 0 && y % 4 == 2 ) || ( x % 4 == 2 && y % 4 == 0 ) ) ? 4 : 5;

				decoder.scale8 [ i ] [ m ] [ position ] = static_cast < uint16_t > ( lists [ 6 + i ] [ k ] * avc_norm8 [ m ] [ kind ] );
			}
		}
	}
}