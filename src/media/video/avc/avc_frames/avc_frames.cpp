#include "media/video/avc/avc_frames/avc_frames.h"
#include "base/math/math.h"

void media::avc_settle ( avc_frame& frame ) {
	frame.used = frame.reference != 0 || frame.waiting || frame.pending;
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

	if ( sequence.order_type == 0 ) {
		int32_t max_lsb = 1 << sequence.order_bits;
		int32_t previous_msb = head.idr ? 0 : decoder.previous_order_msb;
		int32_t previous_lsb = head.idr ? 0 : decoder.previous_order_lsb;
		int32_t msb = previous_msb;

		if ( head.order_lsb < previous_lsb && previous_lsb - head.order_lsb >= max_lsb / 2 )
			msb = previous_msb + max_lsb;
		else if ( head.order_lsb > previous_lsb && head.order_lsb - previous_lsb > max_lsb / 2 )
			msb = previous_msb - max_lsb;

		frame.top = msb + head.order_lsb;
		frame.bottom = frame.top + head.order_bottom;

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

			frame.top = value;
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

			frame.top = expected + head.order_delta [ 0 ];
			frame.bottom = frame.top + sequence.field_offset + head.order_delta [ 1 ];
		}
	}

	frame.order = base::least ( frame.top, frame.bottom );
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

		int32_t before = busy;

		avc_output ( decoder, false );

		busy = 0;

		for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
			if ( decoder.store [ i ].reference != 0 || decoder.store [ i ].waiting )
				busy++;

		if ( busy == before ) {
			int32_t oldest = -1;

			for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
				if ( decoder.store [ i ].reference != 0 && ( oldest < 0 || decoder.store [ i ].wrap < decoder.store [ oldest ].wrap ) )
					oldest = i;

			if ( oldest < 0 )
				break;

			decoder.store [ oldest ].reference = 0;
			avc_settle ( decoder.store [ oldest ] );
		}
	}

	decoder.store.emplace ( );

	return decoder.store.count ( ) - 1;
}

void media::avc_output ( avc_decoder& decoder, bool all ) {
	for ( int32_t guard = 0; guard < 64; guard++ ) {
		int32_t best = -1;

		for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
			if ( decoder.store [ i ].used && decoder.store [ i ].waiting && i != decoder.current && ( best < 0 || decoder.store [ i ].order < decoder.store [ best ].order || ( decoder.store [ i ].order == decoder.store [ best ].order && decoder.store [ i ].serial < decoder.store [ best ].serial ) ) )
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
	int32_t format = sequence.separate ? 0 : sequence.chroma;
	int32_t width = sequence.width_mbs * 16;
	int32_t height = sequence.height_mbs * 16;
	int32_t chroma_width = format == 0 ? 0 : format == 3 ? width : width / 2;
	int32_t chroma_height = format == 0 ? 0 : format == 1 ? height / 2 : height;
	int32_t blocks = sequence.width_mbs * sequence.height_mbs;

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

	for ( int32_t i = 0; i < blocks; i++ ) {
		frame.intra [ i ] = 1;
		frame.fields [ i ] = 0;
	}

	frame.frame_num = decoder.head.frame_num;
	frame.reference = 0;
	frame.waiting = false;
	frame.pending = false;
	frame.idr = decoder.head.idr;
	frame.used = true;
	frame.mmco5 = false;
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
			if ( decoder.store [ i ].reference == 1 ) {
				int32_t wrap = decoder.store [ i ].frame_num > expected ? decoder.store [ i ].frame_num - max_frame : decoder.store [ i ].frame_num;

				decoder.store [ i ].wrap = wrap;

				if ( oldest < 0 || wrap < decoder.store [ oldest ].wrap )
					oldest = i;
			}

			count += decoder.store [ i ].reference != 0 ? 1 : 0;
		}

		if ( count >= base::most ( sequence.references, 1 ) && oldest >= 0 ) {
			decoder.store [ oldest ].reference = 0;
			avc_settle ( decoder.store [ oldest ] );
		}

		avc_open_frame ( decoder, slot );

		avc_frame& frame = decoder.store [ slot ];

		frame.frame_num = expected;
		frame.reference = 1;
		frame.waiting = false;
		frame.order = 0;

		int32_t previous = decoder.current;

		decoder.current = slot;

		for ( int32_t c = 0; c < 3; c++ )
			for ( uint16_t& sample : frame.planes [ c ] )
				sample = static_cast < uint16_t > ( 1 << ( ( c == 0 ? sequence.depth : sequence.chroma_depth ) - 1 ) );

		decoder.current = previous;
		decoder.previous_reference_frame_num = expected;
		expected = ( expected + 1 ) % max_frame;
	}
}

int32_t media::avc_picture_number ( const avc_decoder& decoder, const avc_frame& frame ) {
	int32_t max_frame = 1 << decoder.sequence->frame_bits;

	return frame.frame_num > decoder.head.frame_num ? frame.frame_num - max_frame : frame.frame_num;
}

void media::avc_mark ( avc_decoder& decoder ) {
	avc_frame& now = decoder.store [ decoder.current ];
	const avc_header& head = decoder.head;

	if ( head.reference == 0 )
		return;

	if ( head.idr ) {
		for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
			if ( i == decoder.current )
				continue;

			decoder.store [ i ].reference = 0;
			avc_settle ( decoder.store [ i ] );
		}

		now.reference = head.long_term ? 2 : 1;
		now.long_index = 0;
		decoder.max_long = head.long_term ? 0 : -1;

		return;
	}

	bool made_long = false;

	if ( head.adaptive ) {
		for ( int32_t k = 0; k + 2 < head.operations.count ( ); k += 3 ) {
			int32_t op = head.operations [ k ];
			int32_t first = head.operations [ k + 1 ];
			int32_t second = head.operations [ k + 2 ];

			if ( op == 1 || op == 3 ) {
				int32_t number = head.frame_num - ( first + 1 );

				for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
					avc_frame& frame = decoder.store [ i ];

					if ( i == decoder.current || frame.reference != 1 || avc_picture_number ( decoder, frame ) != number )
						continue;

					if ( op == 1 ) {
						frame.reference = 0;
						avc_settle ( frame );
					} else {
						for ( int32_t j = 0; j < decoder.store.count ( ); j++ ) {
							if ( decoder.store [ j ].reference == 2 && decoder.store [ j ].long_index == second ) {
								decoder.store [ j ].reference = 0;
								avc_settle ( decoder.store [ j ] );
							}
						}

						frame.reference = 2;
						frame.long_index = second;
					}
				}
			} else if ( op == 2 ) {
				for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
					if ( decoder.store [ i ].reference == 2 && decoder.store [ i ].long_index == first ) {
						decoder.store [ i ].reference = 0;
						avc_settle ( decoder.store [ i ] );
					}
				}
			} else if ( op == 4 ) {
				decoder.max_long = second - 1;

				for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
					if ( decoder.store [ i ].reference == 2 && decoder.store [ i ].long_index > decoder.max_long ) {
						decoder.store [ i ].reference = 0;
						avc_settle ( decoder.store [ i ] );
					}
				}
			} else if ( op == 5 ) {
				for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
					if ( i == decoder.current )
						continue;

					decoder.store [ i ].reference = 0;
					avc_settle ( decoder.store [ i ] );
				}

				decoder.max_long = -1;
				now.mmco5 = true;
			} else if ( op == 6 ) {
				for ( int32_t j = 0; j < decoder.store.count ( ); j++ ) {
					if ( j != decoder.current && decoder.store [ j ].reference == 2 && decoder.store [ j ].long_index == second ) {
						decoder.store [ j ].reference = 0;
						avc_settle ( decoder.store [ j ] );
					}
				}

				now.reference = 2;
				now.long_index = second;
				made_long = true;
			}
		}
	} else {
		int32_t count = 0;
		int32_t oldest = -1;

		for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
			avc_frame& frame = decoder.store [ i ];

			if ( i == decoder.current || frame.reference == 0 )
				continue;

			count++;

			if ( frame.reference == 1 && ( oldest < 0 || avc_picture_number ( decoder, frame ) < avc_picture_number ( decoder, decoder.store [ oldest ] ) ) )
				oldest = i;
		}

		if ( count >= base::most ( decoder.sequence->references, 1 ) && oldest >= 0 ) {
			decoder.store [ oldest ].reference = 0;
			avc_settle ( decoder.store [ oldest ] );
		}
	}

	if ( !made_long )
		now.reference = 1;
}

void media::avc_build_lists ( avc_decoder& decoder ) {
	const avc_header& head = decoder.head;
	const avc_frame& now = decoder.store [ decoder.current ];
	int32_t shorts [ 64 ];
	int32_t longs [ 64 ];
	int32_t short_count = 0;
	int32_t long_count = 0;

	decoder.list_count [ 0 ] = 0;
	decoder.list_count [ 1 ] = 0;

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t i = 0; i < 33; i++ )
			decoder.lists [ list ] [ i ] = -1;

	if ( head.kind == 2 )
		return;

	for ( int32_t i = 0; i < decoder.store.count ( ) && short_count < 64 && long_count < 64; i++ ) {
		const avc_frame& frame = decoder.store [ i ];

		if ( i == decoder.current || !frame.used )
			continue;

		if ( frame.reference == 1 )
			shorts [ short_count++ ] = i;
		else if ( frame.reference == 2 )
			longs [ long_count++ ] = i;
	}

	for ( int32_t a = 0; a < long_count; a++ )
		for ( int32_t b = a + 1; b < long_count; b++ )
			if ( decoder.store [ longs [ b ] ].long_index < decoder.store [ longs [ a ] ].long_index ) {
				int32_t swap = longs [ a ];

				longs [ a ] = longs [ b ];
				longs [ b ] = swap;
			}

	if ( head.kind == 0 ) {
		for ( int32_t a = 0; a < short_count; a++ )
			for ( int32_t b = a + 1; b < short_count; b++ )
				if ( avc_picture_number ( decoder, decoder.store [ shorts [ b ] ] ) > avc_picture_number ( decoder, decoder.store [ shorts [ a ] ] ) ) {
					int32_t swap = shorts [ a ];

					shorts [ a ] = shorts [ b ];
					shorts [ b ] = swap;
				}

		for ( int32_t i = 0; i < short_count && decoder.list_count [ 0 ] < 32; i++ )
			decoder.lists [ 0 ] [ decoder.list_count [ 0 ]++ ] = shorts [ i ];
	} else {
		int32_t before [ 64 ];
		int32_t after [ 64 ];
		int32_t before_count = 0;
		int32_t after_count = 0;

		for ( int32_t i = 0; i < short_count; i++ ) {
			if ( decoder.store [ shorts [ i ] ].order < now.order )
				before [ before_count++ ] = shorts [ i ];
			else
				after [ after_count++ ] = shorts [ i ];
		}

		for ( int32_t a = 0; a < before_count; a++ )
			for ( int32_t b = a + 1; b < before_count; b++ )
				if ( decoder.store [ before [ b ] ].order > decoder.store [ before [ a ] ].order ) {
					int32_t swap = before [ a ];

					before [ a ] = before [ b ];
					before [ b ] = swap;
				}

		for ( int32_t a = 0; a < after_count; a++ )
			for ( int32_t b = a + 1; b < after_count; b++ )
				if ( decoder.store [ after [ b ] ].order < decoder.store [ after [ a ] ].order ) {
					int32_t swap = after [ a ];

					after [ a ] = after [ b ];
					after [ b ] = swap;
				}

		for ( int32_t i = 0; i < before_count && decoder.list_count [ 0 ] < 32; i++ )
			decoder.lists [ 0 ] [ decoder.list_count [ 0 ]++ ] = before [ i ];

		for ( int32_t i = 0; i < after_count && decoder.list_count [ 0 ] < 32; i++ )
			decoder.lists [ 0 ] [ decoder.list_count [ 0 ]++ ] = after [ i ];

		for ( int32_t i = 0; i < after_count && decoder.list_count [ 1 ] < 32; i++ )
			decoder.lists [ 1 ] [ decoder.list_count [ 1 ]++ ] = after [ i ];

		for ( int32_t i = 0; i < before_count && decoder.list_count [ 1 ] < 32; i++ )
			decoder.lists [ 1 ] [ decoder.list_count [ 1 ]++ ] = before [ i ];
	}

	for ( int32_t list = 0; list < ( head.kind == 1 ? 2 : 1 ); list++ )
		for ( int32_t i = 0; i < long_count && decoder.list_count [ list ] < 32; i++ )
			decoder.lists [ list ] [ decoder.list_count [ list ]++ ] = longs [ i ];

	if ( head.kind == 1 && decoder.list_count [ 1 ] > 1 && decoder.list_count [ 0 ] == decoder.list_count [ 1 ] ) {
		bool same = true;

		for ( int32_t i = 0; i < decoder.list_count [ 0 ] && same; i++ )
			same = decoder.lists [ 0 ] [ i ] == decoder.lists [ 1 ] [ i ];

		if ( same ) {
			int32_t swap = decoder.lists [ 1 ] [ 0 ];

			decoder.lists [ 1 ] [ 0 ] = decoder.lists [ 1 ] [ 1 ];
			decoder.lists [ 1 ] [ 1 ] = swap;
		}
	}

	for ( int32_t list = 0; list < 2; list++ ) {
		int32_t filled = decoder.list_count [ list ];

		for ( int32_t i = filled; i < head.active [ list ] && filled > 0; i++ )
			decoder.lists [ list ] [ i ] = decoder.lists [ list ] [ filled - 1 ];

		decoder.list_count [ list ] = filled > 0 ? head.active [ list ] : 0;
	}
}

void media::avc_modify_lists ( avc_decoder& decoder ) {
	const avc_header& head = decoder.head;
	int32_t max_frame = 1 << decoder.sequence->frame_bits;

	for ( int32_t list = 0; list < 2; list++ ) {
		int32_t predicted = head.frame_num;
		int32_t index = 0;
		int32_t active = head.active [ list ];

		for ( int32_t k = 0; k + 1 < head.changes [ list ].count ( ); k += 2 ) {
			int32_t op = head.changes [ list ] [ k ];
			int32_t value = head.changes [ list ] [ k + 1 ];
			int32_t found = -1;
			int32_t number = 0;

			if ( op == 0 || op == 1 ) {
				int32_t no_wrap = op == 0 ? predicted - ( value + 1 ) : predicted + ( value + 1 );

				if ( no_wrap < 0 )
					no_wrap += max_frame;
				else if ( no_wrap >= max_frame )
					no_wrap -= max_frame;

				predicted = no_wrap;
				number = no_wrap > head.frame_num ? no_wrap - max_frame : no_wrap;

				for ( int32_t i = 0; i < decoder.store.count ( ) && found < 0; i++ )
					if ( i != decoder.current && decoder.store [ i ].used && decoder.store [ i ].reference == 1 && avc_picture_number ( decoder, decoder.store [ i ] ) == number )
						found = i;
			} else if ( op == 2 ) {
				for ( int32_t i = 0; i < decoder.store.count ( ) && found < 0; i++ )
					if ( i != decoder.current && decoder.store [ i ].used && decoder.store [ i ].reference == 2 && decoder.store [ i ].long_index == value )
						found = i;
			} else {
				continue;
			}

			if ( found < 0 || index > active )
				continue;

			for ( int32_t c = active; c > index; c-- )
				decoder.lists [ list ] [ c ] = decoder.lists [ list ] [ c - 1 ];

			decoder.lists [ list ] [ index++ ] = found;

			int32_t next = index;

			for ( int32_t c = index; c <= active; c++ ) {
				int32_t slot = decoder.lists [ list ] [ c ];
				bool same = slot >= 0 && ( op == 2 ? decoder.store [ slot ].reference == 2 && decoder.store [ slot ].long_index == value : decoder.store [ slot ].reference == 1 && avc_picture_number ( decoder, decoder.store [ slot ] ) == number );

				if ( !same )
					decoder.lists [ list ] [ next++ ] = slot;
			}

			decoder.list_count [ list ] = active;
		}
	}
}