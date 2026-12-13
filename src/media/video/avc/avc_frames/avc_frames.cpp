#include "media/video/avc/avc_frames/avc_frames.h"
#include "media/video/avc/avc_marking/avc_marking.h"
#include "base/math/math.h"

void media::avc_settle ( avc_frame& frame ) {
	frame.used = frame.reference != 0 || frame.waiting || frame.pending;
}

void media::avc_set_marks ( avc_frame& frame, int32_t value ) {
	frame.marks [ 0 ] = value;
	frame.marks [ 1 ] = value;
	frame.reference = value;
	avc_settle ( frame );
}

void media::avc_set_mark ( avc_frame& frame, int32_t parity, int32_t value ) {
	frame.marks [ parity ] = value;
	frame.reference = base::most ( frame.marks [ 0 ], frame.marks [ 1 ] );
	avc_settle ( frame );
}

bool media::avc_frame_kind ( const avc_frame& frame, int32_t kind ) {
	return frame.marks [ 0 ] == kind && frame.marks [ 1 ] == kind && frame.present == 3;
}

bool media::avc_has_kind ( const avc_frame& frame, int32_t kind ) {
	return frame.marks [ 0 ] == kind || frame.marks [ 1 ] == kind;
}

void media::avc_release ( avc_decoder& decoder ) {
	for ( int32_t slot : decoder.ready ) {
		decoder.store [ slot ].pending = false;
		avc_settle ( decoder.store [ slot ] );
	}

	decoder.ready.clear ( );
}

int32_t media::avc_capacity ( const avc_sequence& sequence ) {
	const int32_t levels [ 19 ] [ 2 ] = {
		{ 9, 396 }, { 10, 396 }, { 11, 900 }, { 12, 2376 }, { 13, 2376 }, { 20, 2376 }, { 21, 4752 }, { 22, 8100 }, { 30, 8100 }, { 31, 18000 },
		{ 32, 20480 }, { 40, 32768 }, { 41, 32768 }, { 42, 34816 }, { 50, 110400 }, { 51, 184320 }, { 52, 184320 }, { 60, 696320 }, { 61, 696320 }
	};
	int32_t limit = 696320;
	int32_t frame = sequence.width_mbs * sequence.height_mbs;

	for ( int32_t i = 0; i < 19; i++ )
		if ( levels [ i ] [ 0 ] == sequence.level )
			limit = levels [ i ] [ 1 ];

	int32_t count = base::clamp ( limit / base::most ( frame, 1 ), 1, 16 );

	return base::most ( count, sequence.references );
}

void media::avc_order ( avc_decoder& decoder, avc_frame& frame ) {
	const avc_sequence& sequence = *decoder.sequence;
	const avc_header& head = decoder.head;
	int32_t max_frame = 1 << sequence.frame_bits;
	bool field = decoder.field_picture;
	bool bottom = field && decoder.parity == 1;

	if ( sequence.order_type == 0 ) {
		int32_t max_lsb = 1 << sequence.order_bits;
		int32_t previous_msb = head.idr ? 0 : decoder.previous_order_msb;
		int32_t previous_lsb = head.idr ? 0 : decoder.previous_order_lsb;
		int32_t msb = previous_msb;

		if ( head.order_lsb < previous_lsb && previous_lsb - head.order_lsb >= max_lsb / 2 )
			msb = previous_msb + max_lsb;
		else if ( head.order_lsb > previous_lsb && head.order_lsb - previous_lsb > max_lsb / 2 )
			msb = previous_msb - max_lsb;

		if ( !field ) {
			frame.top = msb + head.order_lsb;
			frame.bottom = frame.top + head.order_bottom;
		} else if ( bottom ) {
			frame.bottom = msb + head.order_lsb;
		} else {
			frame.top = msb + head.order_lsb;
		}

		if ( head.reference != 0 ) {
			decoder.previous_order_msb = msb;
			decoder.previous_order_lsb = head.order_lsb;
		}
	} else {
		int32_t offset = 0;

		if ( !head.idr )
			offset = decoder.previous_frame_num > head.frame_num ? decoder.previous_offset + max_frame : decoder.previous_offset;

		decoder.frame_num_offset = offset;

		if ( sequence.order_type == 2 ) {
			int32_t value = head.idr ? 0 : head.reference == 0 ? 2 * ( offset + head.frame_num ) - 1 : 2 * ( offset + head.frame_num );

			if ( !field || !bottom )
				frame.top = value;

			if ( !field || bottom )
				frame.bottom = value;
		} else {
			int32_t absolute = sequence.cycle != 0 ? offset + head.frame_num : 0;
			int32_t expected = 0;
			int32_t per_cycle = 0;

			if ( head.reference == 0 && absolute > 0 )
				absolute--;

			for ( int32_t i = 0; i < sequence.cycle; i++ )
				per_cycle += sequence.cycle_offsets [ i ];

			if ( absolute > 0 ) {
				int32_t cycles = ( absolute - 1 ) / sequence.cycle;
				int32_t within = ( absolute - 1 ) % sequence.cycle;

				expected = cycles * per_cycle;

				for ( int32_t i = 0; i <= within; i++ )
					expected += sequence.cycle_offsets [ i ];
			}

			if ( head.reference == 0 )
				expected += sequence.non_reference_offset;

			if ( !field ) {
				frame.top = expected + head.order_delta [ 0 ];
				frame.bottom = frame.top + sequence.field_offset + head.order_delta [ 1 ];
			} else if ( bottom ) {
				frame.bottom = expected + sequence.field_offset + head.order_delta [ 0 ];
			} else {
				frame.top = expected + head.order_delta [ 0 ];
			}
		}
	}

	frame.order = frame.present == 1 ? frame.top : frame.present == 2 ? frame.bottom : base::least ( frame.top, frame.bottom );
}

int32_t media::avc_slot ( avc_decoder& decoder ) {
	int32_t capacity = avc_capacity ( *decoder.sequence );

	for ( int32_t guard = 0; guard < 64; guard++ ) {
		int32_t busy = 0;

		for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
			if ( decoder.store [ i ].reference != 0 || decoder.store [ i ].waiting )
				busy++;

		if ( busy < capacity + 1 ) {
			for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
				if ( !decoder.store [ i ].used )
					return i;

			decoder.store.emplace ( );

			return decoder.store.count ( ) - 1;
		}

		int32_t before = decoder.ready.count ( );

		avc_output ( decoder, false );

		if ( decoder.ready.count ( ) == before ) {
			int32_t oldest = -1;

			for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
				if ( avc_has_kind ( decoder.store [ i ], 1 ) && ( oldest < 0 || avc_picture_number ( decoder, decoder.store [ i ] ) < avc_picture_number ( decoder, decoder.store [ oldest ] ) ) )
					oldest = i;

			if ( oldest < 0 )
				break;

			avc_set_marks ( decoder.store [ oldest ], 0 );
		}
	}

	decoder.store.emplace ( );

	return decoder.store.count ( ) - 1;
}

void media::avc_output ( avc_decoder& decoder, bool all ) {
	for ( int32_t guard = 0; guard < 64; guard++ ) {
		int32_t best = -1;

		for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
			if ( decoder.store [ i ].used && decoder.store [ i ].waiting && i != decoder.current && i != decoder.open_field && ( best < 0 || decoder.store [ i ].order < decoder.store [ best ].order || ( decoder.store [ i ].order == decoder.store [ best ].order && decoder.store [ i ].serial < decoder.store [ best ].serial ) ) )
				best = i;

		if ( best < 0 )
			return;

		decoder.store [ best ].waiting = false;
		decoder.store [ best ].pending = true;
		avc_settle ( decoder.store [ best ] );
		decoder.ready.push ( best );

		if ( !all )
			return;
	}
}

void media::avc_open_frame ( avc_decoder& decoder, int32_t slot ) {
	const avc_sequence& sequence = *decoder.sequence;
	avc_frame& frame = decoder.store [ slot ];
	int32_t format = sequence.separate ? 3 : sequence.chroma;
	int32_t width = sequence.width_mbs * 16;
	int32_t height = sequence.height_mbs * 16;
	int32_t chroma_width = format == 0 ? 0 : format == 3 ? width : width / 2;
	int32_t chroma_height = format == 0 ? 0 : format == 1 ? height / 2 : height;
	int32_t blocks = sequence.width_mbs * sequence.height_mbs * ( sequence.separate ? 3 : 1 );

	frame.width = width;
	frame.height = height;
	frame.chroma_width = chroma_width;
	frame.chroma_height = chroma_height;
	frame.planes [ 0 ].resize ( width * height );
	frame.planes [ 1 ].resize ( chroma_width * chroma_height );
	frame.planes [ 2 ].resize ( chroma_width * chroma_height );

	for ( int32_t c = 1; c < 3 && format == 0; c++ )
		frame.planes [ c ].clear ( );

	frame.vectors.resize ( blocks * 16 * 4 );
	frame.indexes.resize ( blocks * 16 * 2 );
	frame.targets.resize ( blocks * 16 * 2 );
	frame.intra.resize ( blocks );
	frame.fields.resize ( blocks );
	frame.adaptive = decoder.mbaff;
	frame.field_coded = decoder.field_picture;

	for ( int32_t i = 0; i < blocks; i++ ) {
		frame.intra [ i ] = 1;
		frame.fields [ i ] = 0;
	}

	frame.frame_num = decoder.head.frame_num;
	frame.marks [ 0 ] = 0;
	frame.marks [ 1 ] = 0;
	frame.reference = 0;
	frame.present = 0;
	frame.first_reference = decoder.head.reference != 0;
	frame.waiting = false;
	frame.pending = false;
	frame.idr = decoder.head.idr;
	frame.used = true;
	frame.mmco5 = false;
	frame.skipped = false;
	frame.long_index = 0;
	frame.id = decoder.next_id++;
	frame.serial = decoder.serial++;
}

void media::avc_fill_gaps ( avc_decoder& decoder ) {
	const avc_sequence& sequence = *decoder.sequence;
	int32_t max_frame = 1 << sequence.frame_bits;
	int32_t expected = ( decoder.previous_reference_frame_num + 1 ) % max_frame;

	if ( decoder.head.idr || decoder.head.frame_num == decoder.previous_reference_frame_num || decoder.head.frame_num == expected || decoder.store.empty ( ) )
		return;

	for ( int32_t guard = 0; guard < 256 && expected != decoder.head.frame_num; guard++ ) {
		int32_t slot = avc_slot ( decoder );
		int32_t count = 0;
		int32_t oldest = -1;

		for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
			if ( avc_has_kind ( decoder.store [ i ], 1 ) ) {
				int32_t wrap = decoder.store [ i ].frame_num > expected ? decoder.store [ i ].frame_num - max_frame : decoder.store [ i ].frame_num;

				decoder.store [ i ].wrap = wrap;

				if ( oldest < 0 || wrap < decoder.store [ oldest ].wrap )
					oldest = i;
			}

			count += decoder.store [ i ].reference != 0 ? 1 : 0;
		}

		if ( count >= base::most ( sequence.references, 1 ) && oldest >= 0 )
			avc_set_marks ( decoder.store [ oldest ], 0 );

		bool field = decoder.field_picture;

		decoder.field_picture = false;
		avc_open_frame ( decoder, slot );
		decoder.field_picture = field;

		avc_frame& frame = decoder.store [ slot ];

		frame.frame_num = expected;
		frame.present = 3;
		avc_set_marks ( frame, 1 );
		frame.waiting = false;
		frame.order = 0;

		for ( int32_t c = 0; c < 3; c++ )
			for ( uint16_t& sample : frame.planes [ c ] )
				sample = static_cast < uint16_t > ( 1 << ( ( c == 0 ? sequence.depth : sequence.chroma_depth ) - 1 ) );

		decoder.previous_reference_frame_num = expected;
		expected = ( expected + 1 ) % max_frame;
	}
}