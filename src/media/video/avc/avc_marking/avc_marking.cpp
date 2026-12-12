#include "media/video/avc/avc_marking/avc_marking.h"
#include "media/video/avc/avc_frames/avc_frames.h"
#include "base/math/math.h"

int32_t media::avc_picture_number ( const avc_decoder& decoder, const avc_frame& frame ) {
	int32_t max_frame = 1 << decoder.sequence->frame_bits;

	return frame.frame_num > decoder.head.frame_num ? frame.frame_num - max_frame : frame.frame_num;
}

int32_t media::avc_field_number ( const avc_decoder& decoder, const avc_frame& frame, int32_t parity ) {
	int32_t wrap = avc_picture_number ( decoder, frame );

	if ( !decoder.field_picture )
		return wrap;

	return 2 * wrap + ( parity == decoder.parity ? 1 : 0 );
}

int32_t media::avc_long_number ( const avc_decoder& decoder, const avc_frame& frame, int32_t parity ) {
	if ( !decoder.field_picture )
		return frame.long_index;

	return 2 * frame.long_index + ( parity == decoder.parity ? 1 : 0 );
}

int32_t media::avc_current_number ( const avc_decoder& decoder ) {
	return decoder.field_picture ? 2 * decoder.head.frame_num + 1 : decoder.head.frame_num;
}

void media::avc_unmark_long ( avc_decoder& decoder, int32_t index, int32_t keep ) {
	for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
		avc_frame& frame = decoder.store [ i ];

		if ( i == keep || frame.long_index != index )
			continue;

		for ( int32_t parity = 0; parity < 2; parity++ )
			if ( frame.marks [ parity ] == 2 )
				avc_set_mark ( frame, parity, 0 );
	}
}

bool media::avc_find_short ( avc_decoder& decoder, int32_t number, int32_t& slot, int32_t& parity ) {
	for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
		const avc_frame& frame = decoder.store [ i ];

		if ( !decoder.field_picture ) {
			if ( i != decoder.current && avc_frame_kind ( frame, 1 ) && avc_picture_number ( decoder, frame ) == number ) {
				slot = i;
				parity = -1;

				return true;
			}

			continue;
		}

		for ( int32_t p = 0; p < 2; p++ ) {
			if ( frame.marks [ p ] == 1 && ( frame.present & ( 1 << p ) ) != 0 && avc_field_number ( decoder, frame, p ) == number ) {
				slot = i;
				parity = p;

				return true;
			}
		}
	}

	return false;
}

void media::avc_slide ( avc_decoder& decoder ) {
	int32_t count = 0;
	int32_t oldest = -1;

	for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
		avc_frame& frame = decoder.store [ i ];

		if ( i == decoder.current || frame.reference == 0 )
			continue;

		count++;

		if ( avc_has_kind ( frame, 1 ) && ( oldest < 0 || avc_picture_number ( decoder, frame ) < avc_picture_number ( decoder, decoder.store [ oldest ] ) ) )
			oldest = i;
	}

	if ( count >= base::most ( decoder.sequence->references, 1 ) && oldest >= 0 ) {
		avc_frame& frame = decoder.store [ oldest ];

		for ( int32_t parity = 0; parity < 2; parity++ )
			if ( frame.marks [ parity ] == 1 )
				avc_set_mark ( frame, parity, 0 );
	}
}

void media::avc_mark ( avc_decoder& decoder ) {
	avc_frame& now = decoder.store [ decoder.current ];
	const avc_header& head = decoder.head;
	bool field = decoder.field_picture;
	int32_t parity = decoder.parity;

	if ( head.reference == 0 )
		return;

	if ( head.idr ) {
		for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
			if ( i != decoder.current )
				avc_set_marks ( decoder.store [ i ], 0 );

		if ( field )
			avc_set_mark ( now, parity, head.long_term ? 2 : 1 );
		else
			avc_set_marks ( now, head.long_term ? 2 : 1 );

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
				int32_t slot = -1;
				int32_t which = -1;

				if ( !avc_find_short ( decoder, avc_current_number ( decoder ) - ( first + 1 ), slot, which ) )
					continue;

				avc_frame& frame = decoder.store [ slot ];

				if ( op == 1 ) {
					if ( which < 0 )
						avc_set_marks ( frame, 0 );
					else
						avc_set_mark ( frame, which, 0 );

					continue;
				}

				bool other_long = which >= 0 && frame.marks [ 1 - which ] == 2 && frame.long_index == second;

				avc_unmark_long ( decoder, second, other_long ? slot : -1 );

				if ( which >= 0 && frame.marks [ 1 - which ] == 2 && frame.long_index != second )
					avc_set_mark ( frame, 1 - which, 0 );

				if ( which < 0 )
					avc_set_marks ( frame, 2 );
				else
					avc_set_mark ( frame, which, 2 );

				frame.long_index = second;
			} else if ( op == 2 ) {
				for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
					avc_frame& frame = decoder.store [ i ];

					if ( !field ) {
						if ( i != decoder.current && avc_frame_kind ( frame, 2 ) && frame.long_index == first )
							avc_set_marks ( frame, 0 );

						continue;
					}

					for ( int32_t p = 0; p < 2; p++ )
						if ( frame.marks [ p ] == 2 && avc_long_number ( decoder, frame, p ) == first )
							avc_set_mark ( frame, p, 0 );
				}
			} else if ( op == 4 ) {
				decoder.max_long = second - 1;

				for ( int32_t i = 0; i < decoder.store.count ( ); i++ ) {
					avc_frame& frame = decoder.store [ i ];

					if ( frame.long_index > decoder.max_long )
						for ( int32_t p = 0; p < 2; p++ )
							if ( frame.marks [ p ] == 2 )
								avc_set_mark ( frame, p, 0 );
				}
			} else if ( op == 5 ) {
				for ( int32_t i = 0; i < decoder.store.count ( ); i++ )
					if ( i != decoder.current )
						avc_set_marks ( decoder.store [ i ], 0 );

				if ( field )
					avc_set_mark ( now, 1 - parity, 0 );

				decoder.max_long = -1;
				now.mmco5 = true;
			} else if ( op == 6 ) {
				avc_unmark_long ( decoder, second, decoder.current );

				if ( field && now.marks [ 1 - parity ] == 2 && now.long_index != second )
					avc_set_mark ( now, 1 - parity, 0 );

				if ( field )
					avc_set_mark ( now, parity, 2 );
				else
					avc_set_marks ( now, 2 );

				now.long_index = second;
				made_long = true;
			}
		}
	} else if ( !( field && decoder.second_field && now.marks [ 1 - parity ] != 0 ) ) {
		avc_slide ( decoder );
	}

	if ( made_long )
		return;

	if ( !field )
		avc_set_marks ( now, 1 );
	else if ( decoder.second_field && now.marks [ 1 - parity ] == 2 )
		avc_set_mark ( now, parity, 2 );
	else
		avc_set_mark ( now, parity, 1 );
}