#include "media/video/avc/avc_state/avc_state.h"

void media::avc_reset ( avc_decoder& decoder ) {
	decoder.store.clear ( );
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