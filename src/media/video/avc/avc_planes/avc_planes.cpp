#include "media/video/avc/avc_planes/avc_planes.h"

int32_t media::avc_plane_index ( const avc_decoder& decoder, int32_t plane ) {
	return plane == 0 && decoder.sequence->separate ? decoder.plane_id : plane;
}

int32_t media::avc_plane_offset ( const avc_decoder& decoder ) {
	return decoder.sequence->separate ? decoder.plane_id * decoder.sequence->width_mbs * decoder.sequence->height_mbs : 0;
}

void media::avc_select_plane ( avc_decoder& decoder, int32_t id ) {
	if ( id == decoder.plane_id || id < 0 || id > 2 )
		return;

	base::list < avc_block > held = static_cast < base::list < avc_block >&& > ( decoder.blocks );

	decoder.blocks = static_cast < base::list < avc_block >&& > ( decoder.plane_blocks [ id ] );
	decoder.plane_blocks [ decoder.plane_id ] = static_cast < base::list < avc_block >&& > ( held );
	decoder.plane_id = id;
}