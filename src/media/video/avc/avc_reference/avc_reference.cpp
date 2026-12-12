#include "media/video/avc/avc_reference/avc_reference.h"
#include "media/video/avc/avc_planes/avc_planes.h"

int32_t media::avc_now_parity ( const avc_decoder& decoder, int32_t address ) {
	if ( decoder.field_picture )
		return decoder.parity;

	return decoder.mbaff && decoder.blocks [ address ].field ? address % 2 : -1;
}

bool media::avc_reference_of ( const avc_decoder& decoder, int32_t address, int32_t list, int32_t reference, int32_t& slot, int32_t& parity ) {
	slot = -1;
	parity = -1;

	if ( reference < 0 )
		return false;

	if ( decoder.field_picture ) {
		if ( reference >= decoder.list_count [ list ] )
			return false;

		slot = decoder.lists [ list ] [ reference ];
		parity = decoder.list_parity [ list ] [ reference ];

		return slot >= 0;
	}

	int32_t now = avc_now_parity ( decoder, address );
	int32_t entry = now >= 0 ? reference >> 1 : reference;

	if ( entry >= decoder.list_count [ list ] )
		return false;

	slot = decoder.lists [ list ] [ entry ];
	parity = now >= 0 ? ( ( reference & 1 ) != 0 ? 1 - now : now ) : -1;

	return slot >= 0;
}

int32_t media::avc_motion_address ( const avc_decoder& decoder, int32_t address ) {
	return avc_plane_offset ( decoder ) + ( decoder.field_picture ? decoder.parity * decoder.width_mbs * decoder.height_mbs + address : address );
}

int32_t media::avc_target ( const avc_decoder& decoder, int32_t slot, int32_t parity ) {
	return slot >= 0 ? decoder.store [ slot ].id * 4 + parity + 1 : -1;
}

int32_t media::avc_field_order ( const avc_frame& frame, int32_t parity ) {
	if ( parity < 0 )
		return frame.present == 1 ? frame.top : frame.present == 2 ? frame.bottom : frame.order;

	return parity == 0 ? frame.top : frame.bottom;
}

bool media::avc_long_term ( const avc_frame& frame, int32_t parity ) {
	if ( parity < 0 )
		return frame.marks [ 0 ] == 2 && frame.marks [ 1 ] == 2;

	return frame.marks [ parity ] == 2;
}

int32_t media::avc_find_reference ( const avc_decoder& decoder, int32_t list, int32_t id, int32_t parity ) {
	for ( int32_t i = 0; i < decoder.list_count [ list ]; i++ ) {
		int32_t slot = decoder.lists [ list ] [ i ];

		if ( slot >= 0 && decoder.store [ slot ].id == id && ( parity < 0 || decoder.list_parity [ list ] [ i ] == parity ) )
			return i;
	}

	return -1;
}