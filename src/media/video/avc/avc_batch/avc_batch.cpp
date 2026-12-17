#include "media/video/avc/avc_batch/avc_batch.h"
#include "media/video/avc/avc_build/avc_build.h"
#include "host/threads/threads.h"

media::avc_batch media::avc_batch_now;

void media::avc_batch_begin ( avc_decoder& decoder, bool allowed ) {
	avc_batch& batch = avc_batch_now;

	avc_batch_flush ( decoder );
	batch.on = allowed && !decoder.mbaff && host::share_hands ( ) > 1;
}

void media::avc_batch_keep ( avc_decoder& decoder, int32_t address ) {
	avc_batch& batch = avc_batch_now;

	if ( !batch.on ) {
		avc_build_macroblock ( decoder, address );

		return;
	}

	avc_batch_page& page = batch.pages [ batch.filling ];
	int32_t limit = decoder.width_mbs * 16;

	if ( page.works.count ( ) < limit )
		page.works.resize ( limit );

	if ( decoder.blocks [ address ].skip ) {
		page.slots.push ( -1 );
	} else {
		page.works [ page.used ] = decoder.work;
		page.slots.push ( page.used++ );
	}

	page.addresses.push ( address );

	if ( page.addresses.count ( ) >= limit )
		avc_batch_hand ( decoder, false );
}

bool media::avc_batch_ready ( avc_batch_page& page ) {
	int32_t count = page.addresses.count ( );
	avc_decoder& decoder = *page.decoder;
	int32_t columns = decoder.width_mbs;

	for ( int32_t i = 1; i < count; i++ )
		if ( page.addresses [ i ] != page.addresses [ 0 ] + i )
			return false;

	int32_t first = page.addresses [ 0 ];
	int32_t last = page.addresses [ count - 1 ];
	int32_t rows = last / columns - first / columns + 1;

	page.first_row = first / columns;
	page.first_column = first % columns;
	page.done.resize ( rows );

	for ( int32_t i = 0; i < rows; i++ )
		page.done [ i ] = i == 0 ? page.first_column : 0;

	return true;
}

void media::avc_batch_clear ( avc_batch_page& page ) {
	page.addresses.clear ( );
	page.slots.clear ( );
	page.used = 0;
}

void media::avc_batch_hand ( avc_decoder& decoder, bool wait ) {
	avc_batch& batch = avc_batch_now;
	avc_batch_page& page = batch.pages [ batch.filling ];

	if ( batch.running ) {
		host::share_join ( batch.slot );
		batch.running = false;
	}

	avc_batch_clear ( batch.pages [ batch.filling ^ 1 ] );

	if ( page.addresses.empty ( ) )
		return;

	page.decoder = &decoder;
	page.zero = &batch.zero;

	if ( !avc_batch_ready ( page ) ) {
		for ( int32_t i = 0; i < page.addresses.count ( ); i++ )
			avc_batch_one ( page, i );

		avc_batch_clear ( page );

		return;
	}

	int32_t slot = wait ? -1 : host::share_launch ( avc_batch_rows, &page, page.done.count ( ), 1 );

	if ( slot < 0 ) {
		host::share_each ( avc_batch_rows, &page, page.done.count ( ) );
		avc_batch_clear ( page );

		return;
	}

	batch.slot = slot;
	batch.running = true;
	batch.filling ^= 1;
}

void media::avc_batch_flush ( avc_decoder& decoder ) {
	avc_batch_hand ( decoder, true );
}

void media::avc_batch_one ( avc_batch_page& page, int32_t index ) {
	avc_lane lane;
	int32_t address = page.addresses [ index ];
	int32_t slot = page.slots [ index ];

	lane.work = slot < 0 ? page.zero : &page.works [ slot ];
	lane.scan = page.decoder->blocks [ address ].field ? 1 : 0;
	avc_build_lane ( *page.decoder, address, lane );
}

void media::avc_batch_rows ( void* context, int32_t first, int32_t last ) {
	avc_batch_page& page = *static_cast < avc_batch_page* > ( context );
	int32_t columns = page.decoder->width_mbs;
	int32_t start = page.addresses [ 0 ];
	int32_t count = page.addresses.count ( );

	for ( int32_t row = first; row < last; row++ ) {
		int32_t x0 = row == 0 ? page.first_column : 0;
		int32_t row_address = ( page.first_row + row ) * columns;

		for ( int32_t x = x0; x < columns; x++ ) {
			int32_t index = row_address + x - start;

			if ( index >= count )
				break;

			int32_t needed = x + 2 < columns ? x + 2 : columns;

			for ( int32_t round = 0; row > 0 && __atomic_load_n ( &page.done [ row - 1 ], __ATOMIC_ACQUIRE ) < needed; round++ )
				host::share_pause ( round );

			avc_batch_one ( page, index );
			__atomic_store_n ( &page.done [ row ], x + 1, __ATOMIC_RELEASE );
		}
	}
}