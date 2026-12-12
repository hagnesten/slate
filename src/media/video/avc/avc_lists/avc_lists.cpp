#include "media/video/avc/avc_lists/avc_lists.h"
#include "media/video/avc/avc_frames/avc_frames.h"
#include "media/video/avc/avc_marking/avc_marking.h"
#include "media/video/avc/avc_reference/avc_reference.h"

int32_t media::avc_entry_order ( const avc_decoder& decoder, int32_t slot ) {
	const avc_frame& frame = decoder.store [ slot ];

	if ( !decoder.field_picture )
		return frame.order;

	if ( slot == decoder.current )
		return avc_field_order ( frame, 1 - decoder.parity );

	return avc_field_order ( frame, -1 );
}

int32_t media::avc_sort_key ( const avc_decoder& decoder, int32_t slot, int32_t key ) {
	if ( key == 0 )
		return avc_picture_number ( decoder, decoder.store [ slot ] );

	if ( key == 1 )
		return decoder.store [ slot ].long_index;

	return avc_entry_order ( decoder, slot );
}

void media::avc_sort ( const avc_decoder& decoder, int32_t* slots, int32_t count, int32_t key, bool ascending ) {
	for ( int32_t a = 0; a < count; a++ ) {
		for ( int32_t b = a + 1; b < count; b++ ) {
			int32_t va = avc_sort_key ( decoder, slots [ a ], key );
			int32_t vb = avc_sort_key ( decoder, slots [ b ], key );

			if ( ascending ? vb < va : vb > va ) {
				int32_t swap = slots [ a ];

				slots [ a ] = slots [ b ];
				slots [ b ] = swap;
			}
		}
	}
}

void media::avc_append ( avc_decoder& decoder, int32_t list, int32_t slot, int32_t parity ) {
	if ( decoder.list_count [ list ] >= 32 )
		return;

	decoder.lists [ list ] [ decoder.list_count [ list ] ] = slot;
	decoder.list_parity [ list ] [ decoder.list_count [ list ] ] = parity;
	decoder.list_count [ list ]++;
}

void media::avc_split_fields ( avc_decoder& decoder, const int32_t* frames, int32_t count, int32_t kind, int32_t list ) {
	int32_t next [ 2 ] = { };
	int32_t order [ 2 ] = { decoder.parity, 1 - decoder.parity };

	while ( next [ 0 ] < count || next [ 1 ] < count ) {
		for ( int32_t side : order ) {
			for ( ; next [ side ] < count; next [ side ]++ ) {
				int32_t slot = frames [ next [ side ] ];
				const avc_frame& frame = decoder.store [ slot ];

				if ( frame.marks [ side ] != kind || ( frame.present & ( 1 << side ) ) == 0 || ( slot == decoder.current && side == decoder.parity ) )
					continue;

				avc_append ( decoder, list, slot, side );
				next [ side ]++;

				break;
			}
		}
	}
}

void media::avc_fill_list ( avc_decoder& decoder, int32_t list, const int32_t* frames, int32_t count, int32_t kind ) {
	if ( decoder.field_picture ) {
		avc_split_fields ( decoder, frames, count, kind, list );

		return;
	}

	for ( int32_t i = 0; i < count; i++ )
		avc_append ( decoder, list, frames [ i ], -1 );
}

void media::avc_build_lists ( avc_decoder& decoder ) {
	const avc_header& head = decoder.head;
	const avc_frame& now = decoder.store [ decoder.current ];
	bool field = decoder.field_picture;
	int32_t shorts [ 64 ];
	int32_t longs [ 64 ];
	int32_t short_count = 0;
	int32_t long_count = 0;

	decoder.list_count [ 0 ] = 0;
	decoder.list_count [ 1 ] = 0;

	for ( int32_t list = 0; list < 2; list++ ) {
		for ( int32_t i = 0; i < 33; i++ ) {
			decoder.lists [ list ] [ i ] = -1;
			decoder.list_parity [ list ] [ i ] = -1;
		}
	}

	if ( head.kind == 2 )
		return;

	for ( int32_t i = 0; i < decoder.store.count ( ) && short_count < 64 && long_count < 64; i++ ) {
		const avc_frame& frame = decoder.store [ i ];

		if ( !frame.used || ( i == decoder.current && !( field && decoder.second_field ) ) )
			continue;

		if ( !field ) {
			if ( avc_frame_kind ( frame, 1 ) )
				shorts [ short_count++ ] = i;
			else if ( avc_frame_kind ( frame, 2 ) )
				longs [ long_count++ ] = i;

			continue;
		}

		bool has_short = false;
		bool has_long = false;

		for ( int32_t p = 0; p < 2; p++ ) {
			if ( ( frame.present & ( 1 << p ) ) == 0 || ( i == decoder.current && p == decoder.parity ) )
				continue;

			has_short = has_short || frame.marks [ p ] == 1;
			has_long = has_long || frame.marks [ p ] == 2;
		}

		if ( has_short )
			shorts [ short_count++ ] = i;

		if ( has_long )
			longs [ long_count++ ] = i;
	}

	avc_sort ( decoder, longs, long_count, 1, true );

	if ( head.kind == 0 ) {
		avc_sort ( decoder, shorts, short_count, 0, false );
		avc_fill_list ( decoder, 0, shorts, short_count, 1 );
		avc_fill_list ( decoder, 0, longs, long_count, 2 );
	} else {
		int32_t current_order = field ? avc_field_order ( now, decoder.parity ) : now.order;
		int32_t before [ 64 ];
		int32_t after [ 64 ];
		int32_t before_count = 0;
		int32_t after_count = 0;

		for ( int32_t i = 0; i < short_count; i++ ) {
			int32_t order = avc_entry_order ( decoder, shorts [ i ] );

			if ( order < current_order || ( field && order == current_order ) )
				before [ before_count++ ] = shorts [ i ];
			else
				after [ after_count++ ] = shorts [ i ];
		}

		avc_sort ( decoder, before, before_count, 2, false );
		avc_sort ( decoder, after, after_count, 2, true );

		int32_t first [ 128 ];
		int32_t second [ 128 ];

		for ( int32_t i = 0; i < before_count; i++ ) {
			first [ i ] = before [ i ];
			second [ after_count + i ] = before [ i ];
		}

		for ( int32_t i = 0; i < after_count; i++ ) {
			first [ before_count + i ] = after [ i ];
			second [ i ] = after [ i ];
		}

		avc_fill_list ( decoder, 0, first, short_count, 1 );
		avc_fill_list ( decoder, 0, longs, long_count, 2 );
		avc_fill_list ( decoder, 1, second, short_count, 1 );
		avc_fill_list ( decoder, 1, longs, long_count, 2 );

		if ( decoder.list_count [ 1 ] > 1 && decoder.list_count [ 0 ] == decoder.list_count [ 1 ] ) {
			bool same = true;

			for ( int32_t i = 0; i < decoder.list_count [ 0 ] && same; i++ )
				same = decoder.lists [ 0 ] [ i ] == decoder.lists [ 1 ] [ i ] && decoder.list_parity [ 0 ] [ i ] == decoder.list_parity [ 1 ] [ i ];

			if ( same ) {
				int32_t slot = decoder.lists [ 1 ] [ 0 ];
				int32_t parity = decoder.list_parity [ 1 ] [ 0 ];

				decoder.lists [ 1 ] [ 0 ] = decoder.lists [ 1 ] [ 1 ];
				decoder.list_parity [ 1 ] [ 0 ] = decoder.list_parity [ 1 ] [ 1 ];
				decoder.lists [ 1 ] [ 1 ] = slot;
				decoder.list_parity [ 1 ] [ 1 ] = parity;
			}
		}
	}

	for ( int32_t list = 0; list < 2; list++ ) {
		int32_t filled = decoder.list_count [ list ];

		for ( int32_t i = filled; i < head.active [ list ] && filled > 0; i++ ) {
			decoder.lists [ list ] [ i ] = decoder.lists [ list ] [ filled - 1 ];
			decoder.list_parity [ list ] [ i ] = decoder.list_parity [ list ] [ filled - 1 ];
		}

		decoder.list_count [ list ] = filled > 0 ? head.active [ list ] : 0;
	}
}

bool media::avc_find_long ( const avc_decoder& decoder, int32_t number, int32_t& slot, int32_t& parity ) {
	for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
		const avc_frame& frame = decoder.store [ i ];

		if ( !decoder.field_picture ) {
			if ( i != decoder.current && avc_frame_kind ( frame, 2 ) && frame.long_index == number ) {
				slot = i;
				parity = -1;

				return true;
			}

			continue;
		}

		for ( int32_t p = 0; p < 2; p++ ) {
			if ( frame.marks [ p ] == 2 && ( frame.present & ( 1 << p ) ) != 0 && !( i == decoder.current && p == decoder.parity ) && avc_long_number ( decoder, frame, p ) == number ) {
				slot = i;
				parity = p;

				return true;
			}
		}
	}

	return false;
}

void media::avc_modify_lists ( avc_decoder& decoder ) {
	const avc_header& head = decoder.head;
	int32_t max_frame = 1 << decoder.sequence->frame_bits;
	int32_t max_number = decoder.field_picture ? 2 * max_frame : max_frame;
	int32_t current = avc_current_number ( decoder );

	for ( int32_t list = 0; list < 2; list++ ) {
		int32_t predicted = current;
		int32_t index = 0;
		int32_t active = head.active [ list ];

		for ( int32_t k = 0; k + 1 < head.changes [ list ].count ( ); k += 2 ) {
			int32_t op = head.changes [ list ] [ k ];
			int32_t value = head.changes [ list ] [ k + 1 ];
			int32_t slot = -1;
			int32_t parity = -1;
			bool found = false;

			if ( op == 0 || op == 1 ) {
				int32_t no_wrap = op == 0 ? predicted - ( value + 1 ) : predicted + ( value + 1 );

				if ( no_wrap < 0 )
					no_wrap += max_number;
				else if ( no_wrap >= max_number )
					no_wrap -= max_number;

				predicted = no_wrap;
				found = avc_find_short ( decoder, no_wrap > current ? no_wrap - max_number : no_wrap, slot, parity );
			} else if ( op == 2 ) {
				found = avc_find_long ( decoder, value, slot, parity );
			} else {
				continue;
			}

			if ( !found || index > active )
				continue;

			for ( int32_t c = active; c > index; c-- ) {
				decoder.lists [ list ] [ c ] = decoder.lists [ list ] [ c - 1 ];
				decoder.list_parity [ list ] [ c ] = decoder.list_parity [ list ] [ c - 1 ];
			}

			decoder.lists [ list ] [ index ] = slot;
			decoder.list_parity [ list ] [ index ] = parity;
			index++;

			int32_t next = index;

			for ( int32_t c = index; c <= active; c++ ) {
				if ( decoder.lists [ list ] [ c ] == slot && decoder.list_parity [ list ] [ c ] == parity )
					continue;

				decoder.lists [ list ] [ next ] = decoder.lists [ list ] [ c ];
				decoder.list_parity [ list ] [ next ] = decoder.list_parity [ list ] [ c ];
				next++;
			}

			decoder.list_count [ list ] = active;
		}
	}
}