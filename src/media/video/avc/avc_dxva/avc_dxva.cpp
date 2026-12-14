#include "media/video/avc/avc_dxva/avc_dxva.h"
#include "media/video/avc/avc_params/avc_params.h"
#include "host/vdec/vdec.h"
#include "base/memory/memory.h"

bool media::avc_dxva_allowed ( const avc_decoder& decoder ) {
	const avc_sequence* sequence = decoder.sequence;
	const avc_picture_set* set = decoder.set;

	if ( !sequence || !set )
		return false;

	return sequence->chroma == 1 && sequence->depth == 8 && sequence->chroma_depth == 8 && !sequence->separate && !sequence->bypass && sequence->frames_only && !sequence->adaptive && !sequence->gaps && set->groups == 1 && !decoder.partitioned && !decoder.head.sp && !decoder.head.si;
}

bool media::avc_dxva_begin ( avc_decoder& decoder ) {
	if ( !decoder.hardware_wanted || decoder.hardware_failed )
		return false;

	if ( decoder.hardware && decoder.hardware_generation != host::vdec_now.generation )
		decoder.hardware = false;

	if ( !decoder.hardware && decoder.head.idr && avc_dxva_allowed ( decoder ) ) {
		decoder.hardware = host::vdec_open ( decoder.sequence->width_mbs * 16, decoder.sequence->height_mbs * 16 );
		decoder.hardware_generation = host::vdec_now.generation;
	}

	if ( decoder.hardware && !avc_dxva_allowed ( decoder ) )
		decoder.hardware_failed = true;

	return decoder.hardware && !decoder.hardware_failed;
}

void media::avc_dxva_keep ( avc_decoder& decoder, int32_t kind ) {
	if ( !decoder.hardware_unit || decoder.hardware_unit_size < 1 ) {
		decoder.hardware_failed = true;

		return;
	}

	uint32_t at = static_cast < uint32_t > ( decoder.hardware_stream.count ( ) );

	decoder.hardware_stream.resize ( static_cast < int32_t > ( at ) + 3 + decoder.hardware_unit_size );

	uint8_t* to = decoder.hardware_stream.data ( ) + at;

	to [ 0 ] = 0;
	to [ 1 ] = 0;
	to [ 2 ] = 1;
	base::copy ( to + 3, decoder.hardware_unit, static_cast < size_t > ( decoder.hardware_unit_size ) );

	decoder.hardware_slices.push ( at );
	decoder.hardware_slices.push ( static_cast < uint32_t > ( decoder.hardware_unit_size + 3 ) );
	decoder.hardware_intra = decoder.hardware_intra && ( kind == 2 || kind == 4 );
}

void media::avc_dxva_fill ( const avc_decoder& decoder, avc_dxva_picture& picture, avc_dxva_matrix& matrix ) {
	const avc_sequence& sequence = *decoder.sequence;
	const avc_picture_set& set = *decoder.set;
	const avc_header& head = decoder.head;
	const avc_frame& now = decoder.store [ decoder.current ];
	uint8_t lists [ 12 ] [ 64 ];
	int32_t entry = 0;

	picture.width_minus1 = static_cast < uint16_t > ( sequence.width_mbs - 1 );
	picture.height_minus1 = static_cast < uint16_t > ( sequence.height_mbs - 1 );
	picture.current = static_cast < uint8_t > ( decoder.current & 127 );
	picture.references = static_cast < uint8_t > ( sequence.references );
	picture.flags = static_cast < uint16_t > ( ( head.switching ? 1 << 3 : 0 ) | ( sequence.chroma & 3 ) << 4 | ( head.reference != 0 ? 1 << 6 : 0 ) | ( set.constrained ? 1 << 7 : 0 ) | ( set.weighted ? 1 << 8 : 0 ) | ( set.bipred & 3 ) << 9 | 1 << 11 | ( sequence.frames_only ? 1 << 12 : 0 ) | ( set.transform8 ? 1 << 13 : 0 ) | ( sequence.level >= 31 ? 1 << 14 : 0 ) | ( decoder.hardware_intra ? 1 << 15 : 0 ) );
	picture.luma_depth_minus8 = static_cast < uint8_t > ( sequence.depth - 8 );
	picture.chroma_depth_minus8 = static_cast < uint8_t > ( sequence.chroma_depth - 8 );
	picture.report = ++host::vdec_now.report;
	picture.current_order [ 0 ] = now.top;
	picture.current_order [ 1 ] = now.bottom;

	for ( int32_t i = 0; i < 16; i++ )
		picture.list [ i ] = 0xFF;

	for ( int32_t i = 0; i < decoder.store.count ( ) && entry < 16; i++ ) {
		const avc_frame& frame = decoder.store [ i ];

		if ( i == decoder.current || !frame.used || ( frame.marks [ 0 ] == 0 && frame.marks [ 1 ] == 0 ) )
			continue;

		bool long_term = frame.marks [ 0 ] == 2 || frame.marks [ 1 ] == 2;

		picture.list [ entry ] = static_cast < uint8_t > ( ( i & 127 ) | ( long_term ? 128 : 0 ) );
		picture.orders [ entry ] [ 0 ] = frame.top;
		picture.orders [ entry ] [ 1 ] = frame.bottom;
		picture.frame_numbers [ entry ] = static_cast < uint16_t > ( long_term ? frame.long_index : frame.frame_num );
		picture.used |= ( frame.marks [ 0 ] != 0 ? 1u : 0u ) << ( entry * 2 );
		picture.used |= ( frame.marks [ 1 ] != 0 ? 1u : 0u ) << ( entry * 2 + 1 );
		entry++;
	}

	picture.qs_minus26 = static_cast < int8_t > ( set.qs - 26 );
	picture.chroma_offset = static_cast < int8_t > ( set.chroma_offset [ 0 ] );
	picture.second_chroma_offset = static_cast < int8_t > ( set.chroma_offset [ 1 ] );
	picture.qp_minus26 = static_cast < int8_t > ( set.qp - 26 );
	picture.active_l0_minus1 = static_cast < uint8_t > ( set.references [ 0 ] - 1 );
	picture.active_l1_minus1 = static_cast < uint8_t > ( set.references [ 1 ] - 1 );
	picture.frame_num = static_cast < uint16_t > ( head.frame_num );
	picture.frame_bits_minus4 = static_cast < uint8_t > ( sequence.frame_bits - 4 );
	picture.order_type = static_cast < uint8_t > ( sequence.order_type );
	picture.order_bits_minus4 = static_cast < uint8_t > ( sequence.order_bits - 4 );
	picture.delta_zero = sequence.delta_zero ? 1 : 0;
	picture.direct8 = sequence.direct8 ? 1 : 0;
	picture.cabac = set.cabac ? 1 : 0;
	picture.bottom_order = set.bottom_order ? 1 : 0;
	picture.groups_minus1 = static_cast < uint8_t > ( set.groups - 1 );
	picture.group_type = static_cast < uint8_t > ( set.group_type );
	picture.deblock = set.deblock ? 1 : 0;
	picture.redundant = set.redundant ? 1 : 0;
	picture.group_rate_minus1 = static_cast < uint16_t > ( set.group_rate - 1 );

	avc_resolve_lists ( sequence, set, lists );

	for ( int32_t i = 0; i < 6; i++ )
		for ( int32_t k = 0; k < 16; k++ )
			matrix.lists4 [ i ] [ k ] = lists [ i ] [ k ];

	for ( int32_t i = 0; i < 2; i++ )
		for ( int32_t k = 0; k < 64; k++ )
			matrix.lists8 [ i ] [ k ] = lists [ 6 + i ] [ k ];
}

bool media::avc_dxva_submit ( avc_decoder& decoder ) {
	int32_t count = decoder.hardware_slices.count ( ) / 2;

	if ( decoder.current < 0 || decoder.current >= host::vdec_surfaces || count < 1 ) {
		decoder.hardware_failed = true;

		return false;
	}

	avc_dxva_picture picture;
	avc_dxva_matrix matrix;
	base::list < avc_dxva_slice > slices;

	avc_dxva_fill ( decoder, picture, matrix );

	while ( decoder.hardware_stream.count ( ) % 128 != 0 )
		decoder.hardware_stream.push ( 0 );

	for ( int32_t i = 0; i < count; i++ ) {
		avc_dxva_slice& slice = slices.emplace ( );

		slice.at = decoder.hardware_slices [ i * 2 ];
		slice.bytes = i + 1 < count ? decoder.hardware_slices [ i * 2 + 1 ] : static_cast < uint32_t > ( decoder.hardware_stream.count ( ) ) - slice.at;
	}

	bool fine = host::vdec_decode ( decoder.current, &picture, static_cast < int32_t > ( sizeof ( picture ) ), &matrix, static_cast < int32_t > ( sizeof ( matrix ) ), slices.data ( ), count * static_cast < int32_t > ( sizeof ( avc_dxva_slice ) ), decoder.hardware_stream.data ( ), decoder.hardware_stream.count ( ), decoder.sequence->width_mbs * decoder.sequence->height_mbs );

	decoder.hardware_stream.clear ( );
	decoder.hardware_slices.clear ( );
	decoder.hardware_intra = true;

	if ( !fine )
		decoder.hardware_failed = true;

	return fine;
}

bool media::avc_dxva_fetch ( avc_decoder& decoder, int32_t slot ) {
	avc_frame& frame = decoder.store [ slot ];

	if ( frame.planes [ 1 ].empty ( ) || decoder.hardware_generation != host::vdec_now.generation || frame.planes [ 0 ].count ( ) < host::vdec_now.width * host::vdec_now.height || !host::vdec_read ( slot, frame.planes [ 0 ].data ( ), frame.planes [ 1 ].data ( ), frame.planes [ 2 ].data ( ), host::vdec_now.width, host::vdec_now.height ) ) {
		decoder.hardware_failed = true;

		return false;
	}

	return true;
}