#include "media/video/avc_encode/avc_wave/avc_wave.h"
#include "media/video/avc/avc_decode/avc_decode.h"
#include "host/threads/threads.h"

media::avc_wave media::avc_wave_now;

void media::avc_wave_keep ( const avc_block& block, const avc_residual& work, const avc_plan& plan, int32_t itype, avc_kept& out ) {
	for ( int32_t i = 0; i < 256; i++ )
		out.luma [ i ] = static_cast < int16_t > ( block.wide ? work.wide [ 0 ] [ i >> 6 ] [ i & 63 ] : work.ac [ 0 ] [ i >> 4 ] [ i & 15 ] );

	for ( int32_t c = 0; c < 2; c++ )
		for ( int32_t i = 0; i < 64; i++ )
			out.chroma [ c ] [ i ] = static_cast < int16_t > ( work.ac [ 1 + c ] [ i >> 4 ] [ i & 15 ] );

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t i = 0; i < 16; i++ )
			out.dc [ c ] [ i ] = static_cast < int16_t > ( work.dc [ c ] [ i ] );

	for ( int32_t p = 0; p < 4; p++ ) {
		out.subs [ p ] = static_cast < int8_t > ( plan.subs [ p ] );

		for ( int32_t k = 0; k < 2; k++ ) {
			out.part_mvd [ p ] [ k ] = static_cast < int16_t > ( plan.part_mvd [ p ] [ k ] );

			for ( int32_t s = 0; s < 4; s++ )
				out.sub_mvd [ p ] [ s ] [ k ] = static_cast < int16_t > ( plan.sub_mvd [ p ] [ s ] [ k ] );
		}
	}

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t k = 0; k < 2; k++ )
			out.list_mvd [ list ] [ k ] = static_cast < int16_t > ( plan.list_mvd [ list ] [ k ] );

	out.shape = static_cast < int8_t > ( plan.shape );
	out.parts = static_cast < int8_t > ( plan.parts );
	out.b_type = static_cast < int8_t > ( plan.b_type );
	out.itype = static_cast < int8_t > ( itype );
}

void media::avc_wave_give ( const avc_block& block, const avc_kept& from, avc_residual& work, avc_plan& plan, int32_t& itype ) {
	if ( block.wide ) {
		for ( int32_t i = 0; i < 256; i++ )
			work.wide [ 0 ] [ i >> 6 ] [ i & 63 ] = from.luma [ i ];
	} else {
		for ( int32_t i = 0; i < 256; i++ )
			work.ac [ 0 ] [ i >> 4 ] [ i & 15 ] = from.luma [ i ];
	}

	for ( int32_t c = 0; c < 2; c++ )
		for ( int32_t i = 0; i < 64; i++ )
			work.ac [ 1 + c ] [ i >> 4 ] [ i & 15 ] = from.chroma [ c ] [ i ];

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t i = 0; i < 16; i++ )
			work.dc [ c ] [ i ] = from.dc [ c ] [ i ];

	for ( int32_t p = 0; p < 4; p++ ) {
		plan.subs [ p ] = from.subs [ p ];

		for ( int32_t k = 0; k < 2; k++ ) {
			plan.part_mvd [ p ] [ k ] = from.part_mvd [ p ] [ k ];

			for ( int32_t s = 0; s < 4; s++ )
				plan.sub_mvd [ p ] [ s ] [ k ] = from.sub_mvd [ p ] [ s ] [ k ];
		}
	}

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t k = 0; k < 2; k++ )
			plan.list_mvd [ list ] [ k ] = from.list_mvd [ list ] [ k ];

	plan.shape = from.shape;
	plan.parts = from.parts;
	plan.b_type = from.b_type;
	itype = from.itype;
}

void media::avc_wave_rows ( void* context, int32_t first, int32_t last ) {
	avc_wave& wave = *static_cast < avc_wave* > ( context );
	avc_decoder& decoder = *wave.decoder;
	int32_t columns = decoder.width_mbs;
	avc_residual work;

	for ( int32_t row = first; row < last; row++ ) {
		for ( int32_t x = 0; x < columns; x++ ) {
			int32_t address = row * columns + x;
			int32_t needed = x + 2 < columns ? x + 2 : columns;
			bool field_read = false;
			avc_plan plan;

			for ( int32_t round = 0; row > 0 && __atomic_load_n ( &wave.done [ ( row - 1 ) * avc_wave_gap ], __ATOMIC_ACQUIRE ) < needed; round++ )
				host::share_pause ( round );

			avc_enter_block ( decoder, address, field_read );

			int32_t itype = avc_decide_macroblock ( *wave.encoder, decoder, address, work, plan );

			if ( !decoder.blocks [ address ].skip )
				avc_wave_keep ( decoder.blocks [ address ], work, plan, itype, wave.kept [ address ] );

			__atomic_store_n ( &wave.done [ row * avc_wave_gap ], x + 1, __ATOMIC_RELEASE );
		}
	}
}

void media::avc_wave_run ( const avc_encoder& encoder, avc_decoder& decoder, avc_arith& engine ) {
	avc_wave& wave = avc_wave_now;
	int32_t columns = decoder.width_mbs;
	int32_t rows = decoder.height_mbs;
	int32_t total = columns * rows;
	avc_residual work;
	avc_plan plan;

	wave.encoder = &encoder;
	wave.decoder = &decoder;

	if ( wave.kept.count ( ) < total )
		wave.kept.resize ( total );

	wave.done.resize ( rows * avc_wave_gap );

	for ( int32_t row = 0; row < rows; row++ )
		wave.done [ row * avc_wave_gap ] = 0;

	bool shared = rows > 1 && host::share_launch ( avc_wave_rows, &wave, rows, 1 );

	if ( !shared )
		avc_wave_rows ( &wave, 0, rows );

	for ( int32_t address = 0; address < total; address++ ) {
		int32_t row = address / columns;
		int32_t x = address % columns;
		int32_t itype = 0;

		for ( int32_t round = 0; shared && __atomic_load_n ( &wave.done [ row * avc_wave_gap ], __ATOMIC_ACQUIRE ) <= x; round++ )
			host::share_pause ( round );

		if ( !decoder.blocks [ address ].skip )
			avc_wave_give ( decoder.blocks [ address ], wave.kept [ address ], work, plan, itype );

		avc_emit_macroblock ( engine, decoder, address, itype, plan, work );
		decoder.previous_address = address;
		avc_put_terminate ( engine, address + 1 == total ? 1 : 0 );
	}

	if ( shared )
		host::share_join ( );
}