#include "media/video/avc/avc_header/avc_header.h"
#include "media/video/avc/avc_reader/avc_reader.h"

void media::avc_read_weights ( base::bits_in& from, const avc_sequence& sequence, avc_header& into ) {
	bool colored = sequence.chroma != 0 && !sequence.separate;

	into.luma_denom = static_cast < int32_t > ( avc_ue ( from ) );

	if ( colored )
		into.chroma_denom = static_cast < int32_t > ( avc_ue ( from ) );

	for ( int32_t list = 0; list < ( into.kind == 1 ? 2 : 1 ); list++ ) {
		for ( int32_t i = 0; i < into.active [ list ] && i < 32; i++ ) {
			into.weights [ list ] [ i ] [ 0 ] = static_cast < int16_t > ( 1 << into.luma_denom );
			into.offsets [ list ] [ i ] [ 0 ] = 0;
			into.weights [ list ] [ i ] [ 1 ] = static_cast < int16_t > ( 1 << into.chroma_denom );
			into.weights [ list ] [ i ] [ 2 ] = static_cast < int16_t > ( 1 << into.chroma_denom );
			into.offsets [ list ] [ i ] [ 1 ] = 0;
			into.offsets [ list ] [ i ] [ 2 ] = 0;
			into.weighted [ list ] [ i ] [ 0 ] = base::bits_take ( from, 1 ) != 0;

			if ( into.weighted [ list ] [ i ] [ 0 ] ) {
				into.weights [ list ] [ i ] [ 0 ] = static_cast < int16_t > ( avc_se ( from ) );
				into.offsets [ list ] [ i ] [ 0 ] = static_cast < int16_t > ( avc_se ( from ) );
			}

			if ( colored ) {
				into.weighted [ list ] [ i ] [ 1 ] = base::bits_take ( from, 1 ) != 0;

				for ( int32_t c = 0; into.weighted [ list ] [ i ] [ 1 ] && c < 2; c++ ) {
					into.weights [ list ] [ i ] [ 1 + c ] = static_cast < int16_t > ( avc_se ( from ) );
					into.offsets [ list ] [ i ] [ 1 + c ] = static_cast < int16_t > ( avc_se ( from ) );
				}
			}
		}
	}
}

bool media::avc_read_header ( avc_decoder& decoder, base::bits_in& from, int32_t unit, int32_t reference, avc_header& into ) {
	into = avc_header { };
	into.unit = unit;
	into.reference = reference;
	into.idr = unit == 5;
	into.first = static_cast < int32_t > ( avc_ue ( from ) );
	into.kind = static_cast < int32_t > ( avc_ue ( from ) ) % 5;
	into.set = static_cast < int32_t > ( avc_ue ( from ) );
	into.sp = into.kind == 3;
	into.si = into.kind == 4;

	if ( into.kind == 3 )
		into.kind = 0;
	else if ( into.kind == 4 )
		into.kind = 2;

	if ( into.set > 255 || !decoder.sets [ into.set ].present )
		return false;

	const avc_picture_set& set = decoder.sets [ into.set ];
	const avc_sequence& sequence = decoder.sequences [ set.sequence ];

	if ( !sequence.present )
		return false;

	if ( sequence.separate )
		into.colour_plane = static_cast < int32_t > ( base::bits_take ( from, 2 ) );

	into.frame_num = static_cast < int32_t > ( base::bits_take ( from, sequence.frame_bits ) );

	if ( !sequence.frames_only ) {
		into.field = base::bits_take ( from, 1 ) != 0;

		if ( into.field )
			into.bottom = base::bits_take ( from, 1 ) != 0;
	}

	if ( into.idr )
		into.idr_id = static_cast < int32_t > ( avc_ue ( from ) );

	if ( sequence.order_type == 0 ) {
		into.order_lsb = static_cast < int32_t > ( base::bits_take ( from, sequence.order_bits ) );

		if ( set.bottom_order && !into.field )
			into.order_bottom = avc_se ( from );
	}

	if ( sequence.order_type == 1 && !sequence.delta_zero ) {
		into.order_delta [ 0 ] = avc_se ( from );

		if ( set.bottom_order && !into.field )
			into.order_delta [ 1 ] = avc_se ( from );
	}

	if ( set.redundant && avc_ue ( from ) != 0 )
		return false;

	if ( into.kind == 1 )
		into.spatial = base::bits_take ( from, 1 ) != 0;

	into.active [ 0 ] = set.references [ 0 ];
	into.active [ 1 ] = set.references [ 1 ];

	if ( into.kind != 2 && base::bits_take ( from, 1 ) ) {
		into.active [ 0 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;

		if ( into.kind == 1 )
			into.active [ 1 ] = static_cast < int32_t > ( avc_ue ( from ) ) + 1;
	}

	if ( into.kind == 2 ) {
		into.active [ 0 ] = 0;
		into.active [ 1 ] = 0;
	}

	if ( into.kind != 1 )
		into.active [ 1 ] = 0;

	if ( into.active [ 0 ] > 32 || into.active [ 1 ] > 32 )
		return false;

	for ( int32_t list = 0; list < ( into.kind == 1 ? 2 : into.kind == 0 ? 1 : 0 ); list++ ) {
		if ( !base::bits_take ( from, 1 ) )
			continue;

		for ( int32_t guard = 0; guard < 100 && !from.failed; guard++ ) {
			uint32_t op = avc_ue ( from );

			if ( op == 3 )
				break;

			if ( op > 5 )
				return false;

			into.changes [ list ].push ( static_cast < int32_t > ( op ) );
			into.changes [ list ].push ( static_cast < int32_t > ( avc_ue ( from ) ) );
		}
	}

	if ( ( set.weighted && into.kind == 0 ) || ( set.bipred == 1 && into.kind == 1 ) )
		avc_read_weights ( from, sequence, into );

	if ( reference != 0 ) {
		if ( into.idr ) {
			into.no_output = base::bits_take ( from, 1 ) != 0;
			into.long_term = base::bits_take ( from, 1 ) != 0;
		} else {
			into.adaptive = base::bits_take ( from, 1 ) != 0;

			for ( int32_t guard = 0; into.adaptive && guard < 100 && !from.failed; guard++ ) {
				uint32_t op = avc_ue ( from );

				if ( op == 0 )
					break;

				if ( op > 6 )
					return false;

				into.operations.push ( static_cast < int32_t > ( op ) );
				into.operations.push ( op == 1 || op == 3 ? static_cast < int32_t > ( avc_ue ( from ) ) : op == 2 ? static_cast < int32_t > ( avc_ue ( from ) ) : 0 );
				into.operations.push ( op == 3 || op == 6 || op == 4 ? static_cast < int32_t > ( avc_ue ( from ) ) : 0 );
			}
		}
	}

	if ( set.cabac && into.kind != 2 )
		into.init = static_cast < int32_t > ( avc_ue ( from ) );

	into.qp = set.qp + avc_se ( from );

	if ( into.sp || into.si ) {
		if ( into.sp )
			into.switching = base::bits_take ( from, 1 ) != 0;

		into.qs = set.qs + avc_se ( from );
	}

	if ( set.deblock ) {
		into.filter = static_cast < int32_t > ( avc_ue ( from ) );

		if ( into.filter != 1 ) {
			into.alpha = avc_se ( from ) * 2;
			into.beta = avc_se ( from ) * 2;
		}
	}

	if ( set.groups > 1 && set.group_type >= 3 && set.group_type <= 5 ) {
		int32_t units = sequence.width_mbs * sequence.map_height;
		int32_t bits = 0;

		while ( ( static_cast < int64_t > ( 1 ) << bits ) * set.group_rate < units + set.group_rate )
			bits++;

		into.group_cycle = static_cast < int32_t > ( base::bits_take ( from, bits ) );
	}

	return !from.failed && into.init <= 2 && into.filter <= 2 && into.qp >= -6 * ( sequence.depth - 8 ) && into.qp <= 51;
}

bool media::avc_new_picture ( const avc_header& now, const avc_header& before, const avc_sequence& sequence ) {
	if ( now.frame_num != before.frame_num || now.set != before.set || now.field != before.field || now.bottom != before.bottom )
		return true;

	if ( ( now.reference == 0 ) != ( before.reference == 0 ) || now.idr != before.idr || ( now.idr && now.idr_id != before.idr_id ) )
		return true;

	if ( sequence.order_type == 0 && ( now.order_lsb != before.order_lsb || now.order_bottom != before.order_bottom ) )
		return true;

	return sequence.order_type == 1 && ( now.order_delta [ 0 ] != before.order_delta [ 0 ] || now.order_delta [ 1 ] != before.order_delta [ 1 ] );
}