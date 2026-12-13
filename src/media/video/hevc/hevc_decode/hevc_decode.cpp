#include "media/video/hevc/hevc_decode/hevc_decode.h"
#include "media/video/hevc/hevc_params/hevc_params.h"
#include "media/video/hevc/hevc_slice/hevc_slice.h"
#include "media/video/hevc/hevc_frames/hevc_frames.h"
#include "media/video/hevc/hevc_syntax/hevc_syntax.h"
#include "media/video/hevc/hevc_deblock/hevc_deblock.h"
#include "media/video/hevc/hevc_sao/hevc_sao.h"
#include "media/video/avc/avc_reader/avc_reader.h"
#include "base/digest/digest.h"
#include "base/math/math.h"

void media::hevc_finish_picture ( hevc_decoder& decoder ) {
	if ( decoder.current < 0 )
		return;

	hevc_picture& picture = decoder.pool [ decoder.current ];

	hevc_deblock ( decoder );
	hevc_apply_sao ( decoder );
	picture.decoding = false;

	for ( int32_t index : decoder.deferred )
		decoder.ready.push ( index );

	decoder.deferred.clear ( );
	decoder.current = -1;
	decoder.first_picture = false;
}

bool media::hevc_start_picture ( hevc_decoder& decoder ) {
	const hevc_pps& pps = decoder.sets [ decoder.slice.pps_id ];
	const hevc_sps& sps = decoder.sequences [ pps.sps_id ];
	int32_t nal = decoder.nal_type;
	bool irap = nal >= 16 && nal <= 23;
	bool rasl = nal == 8 || nal == 9;

	bool changed = decoder.sps && ( decoder.sps->width != sps.width || decoder.sps->height != sps.height || decoder.sps->chroma_format != sps.chroma_format || decoder.sps->depth != sps.depth );
	bool eos = decoder.after_eos;

	decoder.sps = &sps;
	decoder.pps = &pps;

	if ( irap ) {
		decoder.no_rasl_output = nal <= 20 || decoder.first_picture || eos;
		decoder.skip_rasl = decoder.no_rasl_output;
		decoder.after_eos = false;
	} else if ( decoder.first_picture ) {
		return false;
	}

	if ( rasl && decoder.skip_rasl )
		return false;

	if ( !hevc_activate ( decoder ) )
		return false;

	bool fresh = nal <= 20 && irap;

	if ( ( fresh || ( irap && eos ) || changed ) && !decoder.first_picture ) {
		hevc_new_sequence ( decoder, decoder.slice.no_output_prior || ( nal == 21 && eos ) );
		decoder.sequence++;
	}

	hevc_compute_poc ( decoder, decoder.poc );


	bool sub_layer_non_reference = nal <= 14 && ( nal & 1 ) == 0;

	if ( decoder.temporal_id == 0 && !( nal >= 6 && nal <= 9 ) && !sub_layer_non_reference )
		decoder.prev_tid0_poc = decoder.poc;

	if ( ( irap && decoder.no_rasl_output ) || changed ) {
		for ( int32_t i = 0; i < hevc_pool_size; i++ ) {
			decoder.pool [ i ].short_term = false;
			decoder.pool [ i ].long_term = false;
		}
	}

	decoder.current = -1;

	if ( !hevc_apply_rps ( decoder ) )
		return false;

	int32_t index = hevc_allocate ( decoder );

	if ( index < 0 )
		return false;

	hevc_picture& picture = decoder.pool [ index ];

	decoder.current = index;
	picture.poc = decoder.poc;
	picture.sequence = decoder.sequence;
	picture.decoding = true;
	picture.short_term = true;
	picture.long_term = false;
	decoder.picture_output = decoder.slice.output && !( rasl && decoder.no_rasl_output );
	picture.output_needed = decoder.picture_output;
	hevc_bump_ready ( decoder );

	for ( hevc_motion& motion : picture.motion )
		motion = hevc_motion ( );

	int32_t total = sps.ctb_cols * sps.ctb_rows;

	decoder.cell_cols = ( sps.width + 3 ) >> 2;
	decoder.cell_rows = ( sps.height + 3 ) >> 2;
	decoder.cells.resize ( decoder.cell_cols * decoder.cell_rows );

	for ( hevc_cell& cell : decoder.cells )
		cell = hevc_cell ( );

	for ( int32_t k = 0; k < 2; k++ ) {
		decoder.edges [ k ].resize ( decoder.cell_cols * decoder.cell_rows );

		for ( uint8_t& edge : decoder.edges [ k ] )
			edge = 0;
	}

	decoder.ctb_slice_rs.resize ( total );
	decoder.ctb_slice.resize ( total );
	decoder.sao.resize ( total );

	for ( int32_t i = 0; i < total; i++ ) {
		decoder.ctb_slice_rs [ i ] = -1;
		decoder.ctb_slice [ i ] = 0;
		decoder.sao [ i ] = hevc_sao ( );
	}

	decoder.filters.clear ( );

	return true;
}

bool media::hevc_decode_slice ( hevc_decoder& decoder ) {
	base::bits_in from;

	from.data = decoder.rbsp.data ( ) + 2;
	from.size = decoder.rbsp.count ( ) - 2;

	bool first = from.size > 0 && ( from.data [ 0 ] & 0x80 ) != 0;

	if ( first ) {
		hevc_finish_picture ( decoder );
		decoder.skipping = false;
	} else if ( decoder.skipping || decoder.current < 0 ) {
		return true;
	}

	if ( !hevc_slice_header ( decoder, from ) ) {
		if ( first )
			decoder.skipping = true;

		return false;
	}

	if ( first && !hevc_start_picture ( decoder ) ) {
		decoder.skipping = true;

		return true;
	}

	hevc_slice& slice = decoder.slice;

	if ( &decoder.sets [ slice.pps_id ] != decoder.pps )
		decoder.pps = &decoder.sets [ slice.pps_id ];

	if ( !slice.dependent && !hevc_build_lists ( decoder ) )
		return false;

	decoder.no_backward = true;

	for ( int32_t list = 0; list < 2; list++ )
		for ( int32_t i = 0; i < slice.refs [ list ]; i++ )
			if ( slice.list_poc [ list ] [ i ] > decoder.poc )
				decoder.no_backward = false;

	decoder.corrupt = false;

	return hevc_slice_data ( decoder, from.data, from.size );
}

bool media::hevc_decode_nal ( hevc_decoder& decoder, const uint8_t* nal, int64_t size ) {
	if ( size < 2 )
		return true;

	int32_t type = ( nal [ 0 ] >> 1 ) & 63;
	int32_t layer = ( ( nal [ 0 ] & 1 ) << 5 ) | ( nal [ 1 ] >> 3 );
	int32_t temporal = ( nal [ 1 ] & 7 ) - 1;

	if ( layer != 0 )
		return true;

	if ( type == 36 || type == 37 ) {
		hevc_finish_picture ( decoder );
		decoder.after_eos = true;

		return true;
	}

	bool slice = type <= 9 || ( type >= 16 && type <= 21 );

	if ( ( type >= 32 && type <= 35 ) || type == 39 || ( type >= 41 && type <= 44 ) || ( type >= 48 && type <= 55 ) )
		hevc_finish_picture ( decoder );

	if ( type != 33 && type != 34 && !slice )
		return true;

	avc_unescape ( nal, static_cast < int32_t > ( size ), decoder.rbsp );

	base::bits_in from;

	from.data = decoder.rbsp.data ( ) + 2;
	from.size = decoder.rbsp.count ( ) - 2;

	if ( type == 33 )
		return hevc_parse_sps ( decoder, from );

	if ( type == 34 )
		return hevc_parse_pps ( decoder, from );

	decoder.nal_type = type;
	decoder.temporal_id = temporal;

	return hevc_decode_slice ( decoder );
}

bool media::hevc_packet ( hevc_decoder& decoder, const uint8_t* data, int64_t size, int32_t length_size ) {
	bool fine = true;

	if ( length_size > 0 ) {
		int64_t at = 0;

		while ( at + length_size <= size ) {
			int64_t length = 0;

			for ( int32_t i = 0; i < length_size; i++ )
				length = length << 8 | data [ at + i ];

			at += length_size;

			if ( length <= 0 || at + length > size )
				return false;

			if ( !hevc_decode_nal ( decoder, data + at, length ) )
				fine = false;

			at += length;
		}

		return fine;
	}

	int64_t at = 0;
	int64_t start = -1;

	while ( at + 3 <= size ) {
		if ( data [ at ] == 0 && data [ at + 1 ] == 0 && data [ at + 2 ] == 1 ) {
			if ( start >= 0 ) {
				int64_t end = at;

				while ( end > start && data [ end - 1 ] == 0 )
					end--;

				if ( !hevc_decode_nal ( decoder, data + start, end - start ) )
					fine = false;
			}

			at += 3;
			start = at;

			continue;
		}

		at++;
	}

	if ( start >= 0 && start < size ) {
		int64_t end = size;

		while ( end > start && data [ end - 1 ] == 0 )
			end--;

		if ( !hevc_decode_nal ( decoder, data + start, end - start ) )
			fine = false;
	}

	return fine;
}

void media::hevc_end ( hevc_decoder& decoder ) {
	hevc_finish_picture ( decoder );
	hevc_flush ( decoder );
}

void media::hevc_release ( hevc_decoder& decoder ) {
	for ( int32_t index : decoder.ready )
		decoder.pool [ index ].held = false;

	decoder.ready.clear ( );
}

void media::hevc_frame_md5 ( const hevc_picture& picture, uint8_t* digest ) {
	base::list < uint8_t > bytes;
	bool wide = picture.depth > 8;
	int32_t planes = picture.chroma_format == 0 ? 1 : 3;
	int32_t sub_x = picture.chroma_format == 1 || picture.chroma_format == 2 ? 1 : 0;
	int32_t sub_y = picture.chroma_format == 1 ? 1 : 0;

	for ( int32_t c = 0; c < planes; c++ ) {
		int32_t sx = c ? sub_x : 0;
		int32_t sy = c ? sub_y : 0;
		int32_t left = picture.crop_left >> sx;
		int32_t right = ( picture.width - picture.crop_right ) >> sx;
		int32_t top = picture.crop_top >> sy;
		int32_t bottom = ( picture.height - picture.crop_bottom ) >> sy;

		for ( int32_t y = top; y < bottom; y++ ) {
			for ( int32_t x = left; x < right; x++ ) {
				uint16_t value = picture.planes [ c ] [ y * picture.stride [ c ] + x ];

				bytes.push ( static_cast < uint8_t > ( value & 255 ) );

				if ( wide )
					bytes.push ( static_cast < uint8_t > ( value >> 8 ) );
			}
		}
	}

	base::md5 ( bytes.data ( ), bytes.count ( ), digest );
}

void media::hevc_to_rgba ( const hevc_picture& picture, uint8_t* rgba ) {
	int32_t width = picture.width - picture.crop_left - picture.crop_right;
	int32_t height = picture.height - picture.crop_top - picture.crop_bottom;
	int32_t shift = picture.depth - 8;
	int32_t chroma_shift = picture.chroma_depth - 8;
	bool wide_gamut = picture.matrix == 1 || ( picture.matrix == 2 && picture.width >= 1280 );
	bool full = picture.full_range;
	int32_t red_v = wide_gamut ? ( full ? 103206 : 117489 ) : ( full ? 91881 : 104597 );
	int32_t green_u = wide_gamut ? ( full ? 12276 : 13975 ) : ( full ? 22554 : 25675 );
	int32_t green_v = wide_gamut ? ( full ? 30679 : 34925 ) : ( full ? 46802 : 53279 );
	int32_t blue_u = wide_gamut ? ( full ? 121609 : 138438 ) : ( full ? 116130 : 132201 );
	int32_t luma_scale = full ? 65536 : 76309;
	int32_t luma_offset = full ? 0 : 16;
	int32_t sx = picture.chroma_format == 1 || picture.chroma_format == 2 ? 1 : 0;
	int32_t sy = picture.chroma_format == 1 ? 1 : 0;

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			int32_t px = x + picture.crop_left;
			int32_t py = y + picture.crop_top;
			int32_t chroma [ 2 ] = { };

			if ( picture.chroma_format != 0 ) {
				int32_t cx = px >> sx;
				int32_t cy = py >> sy;
				int32_t nx = base::clamp ( sx ? ( ( px & 1 ) ? cx + 1 : cx - 1 ) : cx, 0, picture.chroma_width - 1 );
				int32_t ny = base::clamp ( sy ? ( ( py & 1 ) ? cy + 1 : cy - 1 ) : cy, 0, picture.chroma_height - 1 );

				for ( int32_t k = 0; k < 2; k++ ) {
					const uint16_t* plane = picture.planes [ 1 + k ].data ( );
					int32_t pitch = picture.stride [ 1 + k ];
					int32_t value = ( 9 * plane [ cy * pitch + cx ] + 3 * plane [ cy * pitch + nx ] + 3 * plane [ ny * pitch + cx ] + plane [ ny * pitch + nx ] + 8 ) >> 4;

					chroma [ k ] = ( value >> chroma_shift ) - 128;
				}
			}

			int32_t l = ( ( picture.planes [ 0 ] [ py * picture.stride [ 0 ] + px ] >> shift ) - luma_offset ) * luma_scale;
			uint8_t* pixel = rgba + ( static_cast < int64_t > ( y ) * width + x ) * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( ( l + red_v * chroma [ 1 ] + 32768 ) >> 16, 0, 255 ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( ( l - green_u * chroma [ 0 ] - green_v * chroma [ 1 ] + 32768 ) >> 16, 0, 255 ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( ( l + blue_u * chroma [ 0 ] + 32768 ) >> 16, 0, 255 ) );
			pixel [ 3 ] = 255;
		}
	}
}