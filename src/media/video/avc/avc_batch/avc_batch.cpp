#include "media/video/avc/avc_batch/avc_batch.h"
#include "media/video/avc/avc_build/avc_build.h"
#include "host/threads/threads.h"

media::avc_batch media::avc_batch_now;

void media::avc_batch_begin ( avc_decoder& decoder, bool allowed ) {
	avc_batch& batch = avc_batch_now;

	avc_batch_flush ( decoder );
	batch.on = allowed && !decoder.mbaff && host::share_hands ( ) > 1;
	batch.decoder = &decoder;
}

void media::avc_batch_keep ( avc_decoder& decoder, int32_t address ) {
	avc_batch& batch = avc_batch_now;

	if ( !batch.on ) {
		avc_build_macroblock ( decoder, address );

		return;
	}

	int32_t limit = decoder.width_mbs * 16;

	if ( batch.works.count ( ) < limit )
		batch.works.resize ( limit );

	if ( decoder.blocks [ address ].skip ) {
		batch.slots.push ( -1 );
	} else {
		batch.works [ batch.used ] = decoder.work;
		batch.slots.push ( batch.used++ );
	}

	batch.addresses.push ( address );

	if ( batch.addresses.count ( ) >= limit )
		avc_batch_flush ( decoder );
}

void media::avc_batch_one ( avc_decoder& decoder, int32_t index ) {
	avc_batch& batch = avc_batch_now;
	avc_lane lane;
	int32_t address = batch.addresses [ index ];
	int32_t slot = batch.slots [ index ];

	lane.work = slot < 0 ? &batch.zero : &batch.works [ slot ];
	lane.scan = decoder.blocks [ address ].field ? 1 : 0;
	avc_build_lane ( decoder, address, lane );
}

void media::avc_batch_flush ( avc_decoder& decoder ) {
	avc_batch& batch = avc_batch_now;
	int32_t count = batch.addresses.count ( );
	bool straight = count > 0;

	for ( int32_t i = 1; straight && i < count; i++ )
		straight = batch.addresses [ i ] == batch.addresses [ 0 ] + i;

	if ( count > 0 && !straight ) {
		for ( int32_t i = 0; i < count; i++ )
			avc_batch_one ( decoder, i );
	} else if ( count > 0 ) {
		int32_t columns = decoder.width_mbs;
		int32_t first = batch.addresses [ 0 ];
		int32_t last = batch.addresses [ count - 1 ];
		int32_t rows = last / columns - first / columns + 1;

		batch.decoder = &decoder;
		batch.first_row = first / columns;
		batch.first_column = first % columns;
		batch.done.resize ( rows );

		for ( int32_t i = 0; i < rows; i++ )
			batch.done [ i ] = i == 0 ? batch.first_column : 0;

		host::share_each ( avc_batch_rows, &batch, rows );
	}

	batch.addresses.clear ( );
	batch.slots.clear ( );
	batch.used = 0;
}

void media::avc_batch_rows ( void* context, int32_t first, int32_t last ) {
	avc_batch& batch = *static_cast < avc_batch* > ( context );
	avc_decoder& decoder = *batch.decoder;
	int32_t columns = decoder.width_mbs;
	int32_t start = batch.addresses [ 0 ];
	int32_t count = batch.addresses.count ( );

	for ( int32_t row = first; row < last; row++ ) {
		int32_t x0 = row == 0 ? batch.first_column : 0;
		int32_t row_address = ( batch.first_row + row ) * columns;

		for ( int32_t x = x0; x < columns; x++ ) {
			int32_t index = row_address + x - start;

			if ( index >= count )
				break;

			int32_t needed = x + 2 < columns ? x + 2 : columns;

			for ( int32_t round = 0; row > 0 && __atomic_load_n ( &batch.done [ row - 1 ], __ATOMIC_ACQUIRE ) < needed; round++ )
				host::share_pause ( round );

			avc_batch_one ( decoder, index );
			__atomic_store_n ( &batch.done [ row ], x + 1, __ATOMIC_RELEASE );
		}
	}
}