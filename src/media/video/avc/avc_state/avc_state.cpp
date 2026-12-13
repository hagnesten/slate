#include "media/video/avc/avc_state/avc_state.h"

void media::avc_reset ( avc_decoder& decoder ) {
	for ( avc_frame& each : decoder.store )
		avc_forget_frame ( each );

	decoder.blocks.clear ( );
	decoder.slices.clear ( );
	decoder.ready.clear ( );
	decoder.current = -1;
	decoder.have_previous = false;
	decoder.previous_order_msb = 0;
	decoder.previous_order_lsb = 0;
	decoder.previous_frame_num = 0;
	decoder.previous_offset = 0;
	decoder.previous_reference_frame_num = 0;
	decoder.previous_mmco5 = false;
	decoder.frame_num_offset = 0;
	decoder.max_long = -1;
	decoder.broken = false;
}

void media::avc_forget_frame ( avc_frame& frame ) {
	avc_frame blank;

	for ( int32_t c = 0; c < 3; c++ )
		blank.planes [ c ] = static_cast < base::list < uint16_t >&& > ( frame.planes [ c ] );

	blank.vectors = static_cast < base::list < int16_t >&& > ( frame.vectors );
	blank.indexes = static_cast < base::list < int8_t >&& > ( frame.indexes );
	blank.targets = static_cast < base::list < int32_t >&& > ( frame.targets );
	blank.intra = static_cast < base::list < uint8_t >&& > ( frame.intra );
	blank.fields = static_cast < base::list < uint8_t >&& > ( frame.fields );
	frame = static_cast < avc_frame&& > ( blank );
}