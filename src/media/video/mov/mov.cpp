#include "media/video/mov/mov.h"
#include "media/video/prores/prores.h"
#include "media/sound/aac/aac.h"
#include "media/sound/mp3/mp3.h"
#include "base/memory/memory.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

void media::mov_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes ) {
	for ( int32_t i = bytes - 1; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

void media::mov_tag ( base::list < uint8_t >& out, const char* tag ) {
	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( tag [ i ] ) );
}

void media::mov_open ( mov_writer& into, const char* tag ) {
	into.open.push ( into.file.count ( ) );
	mov_put ( into.file, 0, 4 );
	mov_tag ( into.file, tag );
}

void media::mov_close ( mov_writer& into ) {
	int32_t at = into.open.back ( );
	uint32_t size = static_cast < uint32_t > ( into.file.count ( ) - at );

	into.open.pop ( );

	for ( int32_t i = 0; i < 4; i++ )
		into.file [ at + i ] = static_cast < uint8_t > ( size >> ( ( 3 - i ) * 8 ) );
}

uint32_t media::mov_number ( const uint8_t* at, int32_t bytes ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value = value << 8 | at [ i ];

	return value;
}

uint32_t media::mov_name ( const char* tag ) {
	return mov_number ( reinterpret_cast < const uint8_t* > ( tag ), 4 );
}

void media::mov_release ( mov_writer& into ) {
	if ( !into.sound_coder )
		return;

	into.sound_coder->~aac_encoder ( );
	base::release ( into.sound_coder );
	into.sound_coder = nullptr;
}

void media::mov_begin ( mov_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate, bool plain ) {
	mov_release ( into );
	into = mov_writer { };

	if ( plain && sound_rate > 0 ) {
		into.sound_coder = new ( base::allocate ( sizeof ( aac_encoder ) ) ) aac_encoder ( );
		aac_encoder_start ( *into.sound_coder, sound_rate, 2, mov_sound_bitrate );
	}

	into.width = width;
	into.height = height;
	into.rate = rate > 0.0 ? rate : 24.0;
	into.sound_rate = sound_rate;
	into.plain = plain;
	mov_open ( into, "ftyp" );
	mov_tag ( into.file, plain ? "isom" : "qt  " );
	mov_put ( into.file, 0x200, 4 );
	mov_tag ( into.file, plain ? "isom" : "qt  " );

	if ( plain ) {
		mov_tag ( into.file, "iso2" );
		mov_tag ( into.file, "avc1" );
		mov_tag ( into.file, "mp41" );
	}

	mov_close ( into );
	into.data_at = into.file.count ( );
	mov_put ( into.file, 1, 4 );
	mov_tag ( into.file, "mdat" );
	mov_put ( into.file, 0, 4 );
	mov_put ( into.file, 0, 4 );
}

void media::mov_coded ( mov_writer& into, const uint8_t* setup, int32_t size ) {
	into.setup.clear ( );

	for ( int32_t i = 0; i < size; i++ )
		into.setup.push ( setup [ i ] );
}

void media::mov_frame_shown ( mov_writer& into, const uint8_t* data, int32_t size, int32_t display ) {
	mov_frame ( into, data, size );
	into.frame_display.back ( ) = display;
}

int32_t media::mov_reorder_shift ( const mov_writer& from ) {
	int32_t shift = 0;

	for ( int32_t i = 0; i < from.frame_display.count ( ); i++ )
		shift = i - from.frame_display [ i ] > shift ? i - from.frame_display [ i ] : shift;

	return shift;
}

void media::mov_frame ( mov_writer& into, const uint8_t* jpeg, int32_t size ) {
	into.frame_display.push ( into.frame_at.count ( ) );
	into.frame_at.push ( static_cast < uint64_t > ( spill_at ( into.disk, into.file ) ) );
	into.frame_size.push ( static_cast < uint32_t > ( size ) );
	into.frame_delta.push ( 0 );
	into.file.reserve ( into.file.count ( ) + size );

	for ( int32_t i = 0; i < size; i++ )
		into.file.push ( jpeg [ i ] );

	spill_flush ( into.disk, into.file );
}

void media::mov_not_key ( mov_writer& into ) {
	if ( !into.frame_delta.empty ( ) )
		into.frame_delta.back ( ) = 1;
}

void media::mov_sound_packets ( mov_writer& into, const base::list < base::list < uint8_t > >& packets ) {
	for ( const base::list < uint8_t >& packet : packets ) {
		into.sound_at.push ( static_cast < uint64_t > ( spill_at ( into.disk, into.file ) ) );
		into.sound_count.push ( 1 );
		into.sound_sizes.push ( static_cast < uint32_t > ( packet.count ( ) ) );
		into.file.reserve ( into.file.count ( ) + packet.count ( ) );

		for ( uint8_t each : packet )
			into.file.push ( each );

		spill_flush ( into.disk, into.file );
	}
}

void media::mov_sound ( mov_writer& into, const float* stereo, int32_t frames ) {
	if ( into.sound_rate < 1 || frames < 1 )
		return;

	if ( into.sound_coder ) {
		base::list < base::list < uint8_t > > packets;

		aac_encode_push ( *into.sound_coder, stereo, frames, packets );
		mov_sound_packets ( into, packets );
		into.sound_frames += frames;

		return;
	}

	into.sound_at.push ( static_cast < uint64_t > ( spill_at ( into.disk, into.file ) ) );
	into.sound_count.push ( static_cast < uint32_t > ( frames ) );
	into.file.reserve ( into.file.count ( ) + frames * 4 );

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float scaled = base::clamp ( stereo [ i ], -1.0f, 1.0f ) * 32767.0f;
		int32_t whole = static_cast < int32_t > ( scaled < 0.0f ? scaled - 0.5f : scaled + 0.5f );

		into.file.push ( static_cast < uint8_t > ( whole ) );
		into.file.push ( static_cast < uint8_t > ( whole >> 8 ) );
	}

	into.sound_frames += frames;
	spill_flush ( into.disk, into.file );
}

void media::mov_matrix ( mov_writer& into ) {
	const uint32_t cells [ 9 ] = { 0x00010000, 0, 0, 0, 0x00010000, 0, 0, 0, 0x40000000 };

	for ( uint32_t cell : cells )
		mov_put ( into.file, cell, 4 );
}

void media::mov_data_boxes ( mov_writer& into, const char* kind ) {
	mov_open ( into, "hdlr" );
	mov_put ( into.file, 0, 4 );

	if ( into.plain )
		mov_put ( into.file, 0, 4 );
	else
		mov_tag ( into.file, "mhlr" );

	mov_tag ( into.file, kind );
	mov_put ( into.file, 0, 4 );
	mov_put ( into.file, 0, 4 );
	mov_put ( into.file, 0, 4 );
	mov_put ( into.file, 0, 1 );
	mov_close ( into );
}

void media::mov_end ( mov_writer& into ) {
	base::list < uint8_t >& out = into.file;
	uint32_t scale = static_cast < uint32_t > ( into.rate * 1000.0 + 0.5 );
	uint32_t frames = static_cast < uint32_t > ( into.frame_at.count ( ) );
	uint32_t length = frames * 1000;
	bool coded = into.sound_coder != nullptr;

	if ( coded && into.sound_frames > 0 ) {
		base::list < base::list < uint8_t > > packets;

		aac_encode_finish ( *into.sound_coder, packets );
		mov_sound_packets ( into, packets );
	}

	int64_t data_size = spill_at ( into.disk, out ) - into.data_at;
	bool heard = into.sound_rate > 0 && into.sound_frames > 0;
	bool wide = spill_at ( into.disk, out ) > 0xFFFFFFFFll;
	uint32_t packet_count = static_cast < uint32_t > ( into.sound_sizes.count ( ) );

	spill_number ( into.disk, out, into.data_at + 8, static_cast < uint64_t > ( data_size ), 8 );

	mov_open ( into, "moov" );
	mov_open ( into, "mvhd" );
	mov_put ( out, 0, 4 );
	mov_put ( out, 0, 4 );
	mov_put ( out, 0, 4 );
	mov_put ( out, scale, 4 );
	mov_put ( out, length, 4 );
	mov_put ( out, 0x00010000, 4 );
	mov_put ( out, 0x0100, 2 );

	for ( int32_t i = 0; i < 10; i++ )
		out.push ( 0 );

	mov_matrix ( into );

	for ( int32_t i = 0; i < 6; i++ )
		mov_put ( out, 0, 4 );

	mov_put ( out, heard ? 3 : 2, 4 );
	mov_close ( into );

	for ( int32_t track = 0; track < ( heard ? 2 : 1 ); track++ ) {
		bool sound = track == 1;
		uint32_t media_scale = sound ? static_cast < uint32_t > ( into.sound_rate ) : scale;
		uint32_t media_length = sound ? ( coded ? packet_count * aac_frame_lines : static_cast < uint32_t > ( into.sound_frames ) ) : length;
		uint32_t shown = sound ? static_cast < uint32_t > ( static_cast < double > ( into.sound_frames ) * static_cast < double > ( scale ) / static_cast < double > ( into.sound_rate ) ) : length;
		const base::list < uint64_t >& places = sound ? into.sound_at : into.frame_at;

		mov_open ( into, "trak" );
		mov_open ( into, "tkhd" );
		mov_put ( out, 0x0000000F, 4 );
		mov_put ( out, 0, 4 );
		mov_put ( out, 0, 4 );
		mov_put ( out, static_cast < uint32_t > ( track + 1 ), 4 );
		mov_put ( out, 0, 4 );
		mov_put ( out, shown, 4 );
		mov_put ( out, 0, 4 );
		mov_put ( out, 0, 4 );
		mov_put ( out, 0, 2 );
		mov_put ( out, 0, 2 );
		mov_put ( out, sound ? 0x0100 : 0, 2 );
		mov_put ( out, 0, 2 );
		mov_matrix ( into );
		mov_put ( out, sound ? 0 : static_cast < uint32_t > ( into.width ) << 16, 4 );
		mov_put ( out, sound ? 0 : static_cast < uint32_t > ( into.height ) << 16, 4 );
		mov_close ( into );

		int32_t shift = sound ? 0 : mov_reorder_shift ( into );

		if ( ( sound && coded ) || shift > 0 ) {
			mov_open ( into, "edts" );
			mov_open ( into, "elst" );
			mov_put ( out, 0, 4 );
			mov_put ( out, 1, 4 );
			mov_put ( out, shown, 4 );
			mov_put ( out, sound ? aac_frame_lines : static_cast < uint32_t > ( shift ) * 1000, 4 );
			mov_put ( out, 0x00010000, 4 );
			mov_close ( into );
			mov_close ( into );
		}

		mov_open ( into, "mdia" );
		mov_open ( into, "mdhd" );
		mov_put ( out, 0, 4 );
		mov_put ( out, 0, 4 );
		mov_put ( out, 0, 4 );
		mov_put ( out, media_scale, 4 );
		mov_put ( out, media_length, 4 );
		mov_put ( out, 0, 2 );
		mov_put ( out, 0, 2 );
		mov_close ( into );
		mov_data_boxes ( into, sound ? "soun" : "vide" );
		mov_open ( into, "minf" );

		if ( sound ) {
			mov_open ( into, "smhd" );
			mov_put ( out, 0, 4 );
			mov_put ( out, 0, 4 );
			mov_close ( into );
		} else {
			mov_open ( into, "vmhd" );
			mov_put ( out, 1, 4 );
			mov_put ( out, 0, 4 );
			mov_put ( out, 0, 4 );
			mov_close ( into );
		}

		if ( !into.plain ) {
			mov_open ( into, "hdlr" );
			mov_put ( out, 0, 4 );
			mov_tag ( out, "dhlr" );
			mov_tag ( out, "alis" );
			mov_put ( out, 0, 4 );
			mov_put ( out, 0, 4 );
			mov_put ( out, 0, 4 );
			mov_put ( out, 0, 1 );
			mov_close ( into );
		}

		mov_open ( into, "dinf" );
		mov_open ( into, "dref" );
		mov_put ( out, 0, 4 );
		mov_put ( out, 1, 4 );
		mov_put ( out, 12, 4 );
		mov_tag ( out, into.plain ? "url " : "alis" );
		mov_put ( out, 1, 4 );
		mov_close ( into );
		mov_close ( into );
		mov_open ( into, "stbl" );
		mov_open ( into, "stsd" );
		mov_put ( out, 0, 4 );
		mov_put ( out, 1, 4 );
		bool pictured = !into.setup.empty ( );
		bool prores = into.prores >= 0 && into.prores < 6;
		bool vc3 = into.vc3 > 0;
		const char* title = prores ? prores_names [ into.prores ] : vc3 ? "Avid DNxHR" : pictured ? "H.264" : "Photo JPEG";
		int32_t title_size = base::length ( title );

		mov_open ( into, sound ? ( coded ? "mp4a" : "sowt" ) : prores ? prores_tags [ into.prores ] : vc3 ? into.vc3 >= 1270 ? "AVdh" : "AVdn" : pictured ? "avc1" : "jpeg" );
		mov_put ( out, 0, 4 );
		mov_put ( out, 0, 2 );
		mov_put ( out, 1, 2 );

		if ( sound ) {
			mov_put ( out, into.plain ? 0 : 1, 2 );
			mov_put ( out, 0, 2 );
			mov_put ( out, 0, 4 );
			mov_put ( out, 2, 2 );
			mov_put ( out, 16, 2 );
			mov_put ( out, 0, 2 );
			mov_put ( out, 0, 2 );
			mov_put ( out, static_cast < uint32_t > ( into.sound_rate ) << 16, 4 );

			if ( !into.plain ) {
				mov_put ( out, 1, 4 );
				mov_put ( out, 2, 4 );
				mov_put ( out, 4, 4 );
				mov_put ( out, 2, 4 );
			}

			if ( coded )
				mov_sound_entry ( into );
		} else {
			mov_put ( out, 0, 2 );
			mov_put ( out, 0, 2 );
			mov_put ( out, 0, 4 );
			mov_put ( out, 0, 4 );
			mov_put ( out, into.plain ? 0 : 0x200, 4 );
			mov_put ( out, static_cast < uint32_t > ( into.width ), 2 );
			mov_put ( out, static_cast < uint32_t > ( into.height ), 2 );
			mov_put ( out, 0x00480000, 4 );
			mov_put ( out, 0x00480000, 4 );
			mov_put ( out, 0, 4 );
			mov_put ( out, 1, 2 );
			out.push ( static_cast < uint8_t > ( title_size ) );

			for ( int32_t i = 0; i < 31; i++ )
				out.push ( i < title_size ? static_cast < uint8_t > ( title [ i ] ) : 0 );

			mov_put ( out, prores && into.prores >= 4 ? 32 : 24, 2 );
			mov_put ( out, 0xFFFF, 2 );

			if ( pictured && !prores ) {
				mov_open ( into, "avcC" );

				for ( uint8_t each : into.setup )
					out.push ( each );

				mov_close ( into );
			}
		}

		mov_close ( into );
		mov_close ( into );
		mov_open ( into, "stts" );
		mov_put ( out, 0, 4 );
		mov_put ( out, 1, 4 );
		mov_put ( out, sound ? ( coded ? packet_count : static_cast < uint32_t > ( into.sound_frames ) ) : frames, 4 );
		mov_put ( out, sound ? ( coded ? aac_frame_lines : 1 ) : 1000, 4 );
		mov_close ( into );

		if ( shift > 0 ) {
			mov_open ( into, "ctts" );
			mov_put ( out, 0, 4 );

			int32_t count_place = out.count ( );
			uint32_t entries = 0;

			mov_put ( out, 0, 4 );

			for ( int32_t i = 0; i < into.frame_display.count ( ); ) {
				int32_t offset = into.frame_display [ i ] - i + shift;
				int32_t run = 1;

				while ( i + run < into.frame_display.count ( ) && into.frame_display [ i + run ] - ( i + run ) + shift == offset )
					run++;

				mov_put ( out, static_cast < uint32_t > ( run ), 4 );
				mov_put ( out, static_cast < uint32_t > ( offset ) * 1000, 4 );
				entries++;
				i += run;
			}

			for ( int32_t i = 0; i < 4; i++ )
				out [ count_place + i ] = static_cast < uint8_t > ( entries >> ( ( 3 - i ) * 8 ) );

			mov_close ( into );
		}

		uint32_t keys = 0;

		for ( uint8_t delta : into.frame_delta )
			keys += delta == 0 ? 1 : 0;

		if ( !sound && keys != frames ) {
			mov_open ( into, "stss" );
			mov_put ( out, 0, 4 );
			mov_put ( out, keys, 4 );

			for ( int32_t i = 0; i < into.frame_delta.count ( ); i++ )
				if ( into.frame_delta [ i ] == 0 )
					mov_put ( out, static_cast < uint32_t > ( i + 1 ), 4 );

			mov_close ( into );
		}

		mov_open ( into, "stsc" );
		mov_put ( out, 0, 4 );

		int32_t count_at = out.count ( );
		uint32_t runs = 0;
		uint32_t before = 0;

		mov_put ( out, 0, 4 );

		for ( int32_t i = 0; i < places.count ( ); i++ ) {
			uint32_t each = sound ? into.sound_count [ i ] : 1;

			if ( each == before )
				continue;

			mov_put ( out, static_cast < uint32_t > ( i + 1 ), 4 );
			mov_put ( out, each, 4 );
			mov_put ( out, 1, 4 );
			before = each;
			runs++;
		}

		for ( int32_t i = 0; i < 4; i++ )
			out [ count_at + i ] = static_cast < uint8_t > ( runs >> ( ( 3 - i ) * 8 ) );

		mov_close ( into );
		mov_open ( into, "stsz" );
		mov_put ( out, 0, 4 );
		mov_put ( out, sound && !coded ? 1 : 0, 4 );
		mov_put ( out, sound ? ( coded ? packet_count : static_cast < uint32_t > ( into.sound_frames ) ) : frames, 4 );

		for ( int32_t i = 0; !sound && i < into.frame_size.count ( ); i++ )
			mov_put ( out, into.frame_size [ i ], 4 );

		for ( int32_t i = 0; sound && coded && i < into.sound_sizes.count ( ); i++ )
			mov_put ( out, into.sound_sizes [ i ], 4 );

		mov_close ( into );
		mov_open ( into, wide ? "co64" : "stco" );
		mov_put ( out, 0, 4 );
		mov_put ( out, static_cast < uint32_t > ( places.count ( ) ), 4 );

		for ( uint64_t place : places ) {
			if ( wide )
				mov_put ( out, static_cast < uint32_t > ( place >> 32 ), 4 );

			mov_put ( out, static_cast < uint32_t > ( place ), 4 );
		}

		mov_close ( into );
		mov_close ( into );
		mov_close ( into );
		mov_close ( into );
		mov_close ( into );
	}

	mov_close ( into );
	mov_release ( into );
}

void media::mov_sound_entry ( mov_writer& into ) {
	base::list < uint8_t >& out = into.file;
	uint8_t config [ 2 ] = { };
	uint32_t average = static_cast < uint32_t > ( mov_sound_bitrate );

	aac_specific_config ( *into.sound_coder, config );
	mov_open ( into, "esds" );
	mov_put ( out, 0, 4 );
	out.push ( 0x03 );
	out.push ( 25 );
	mov_put ( out, 2, 2 );
	out.push ( 0 );
	out.push ( 0x04 );
	out.push ( 17 );
	out.push ( 0x40 );
	out.push ( 0x15 );
	mov_put ( out, 6144 / 8 * 2, 3 );
	mov_put ( out, average, 4 );
	mov_put ( out, average, 4 );
	out.push ( 0x05 );
	out.push ( 2 );
	out.push ( config [ 0 ] );
	out.push ( config [ 1 ] );
	out.push ( 0x06 );
	out.push ( 1 );
	out.push ( 0x02 );
	mov_close ( into );
}

bool media::mov_is ( const uint8_t* data, int64_t size ) {
	if ( size < 16 )
		return false;

	uint32_t first = mov_number ( data + 4, 4 );

	return first == mov_name ( "ftyp" ) || first == mov_name ( "moov" ) || first == mov_name ( "mdat" ) || first == mov_name ( "wide" ) || first == mov_name ( "free" );
}

int32_t media::mov_descriptor ( const uint8_t* in, int64_t room, int64_t& at, int32_t& tag ) {
	if ( at + 2 > room )
		return -1;

	tag = in [ at++ ];

	int32_t length = 0;

	for ( int32_t i = 0; i < 4 && at < room; i++ ) {
		uint8_t byte = in [ at++ ];

		length = ( length << 7 ) | ( byte & 0x7F );

		if ( !( byte & 0x80 ) )
			break;
	}

	return at + length <= room ? length : -1;
}

void media::mov_esds ( const uint8_t* in, int64_t room, mov_track& track ) {
	int64_t at = 4;
	int32_t tag = 0;
	int32_t length = mov_descriptor ( in, room, at, tag );

	if ( length < 0 || tag != 3 || at + 3 > room )
		return;

	uint8_t flags = in [ at + 2 ];

	at += 3;

	if ( flags & 0x80 )
		at += 2;

	if ( ( flags & 0x40 ) && at < room )
		at += 1 + in [ at ];

	if ( flags & 0x20 )
		at += 2;

	length = mov_descriptor ( in, room, at, tag );

	if ( length < 13 || tag != 4 )
		return;

	track.sound_object = in [ at ];

	int64_t end = at + length;

	at += 13;

	while ( at < end ) {
		length = mov_descriptor ( in, end, at, tag );

		if ( length < 0 )
			return;

		if ( tag == 5 ) {
			track.sound_setup.clear ( );

			for ( int32_t i = 0; i < length; i++ )
				track.sound_setup.push ( in [ at + i ] );
		}

		at += length;
	}
}

void media::mov_sound_boxes ( const uint8_t* in, int64_t from, int64_t room, mov_track& track, int32_t depth ) {
	for ( int64_t at = from; at + 8 <= room; ) {
		int64_t size = mov_number ( in + at, 4 );
		uint32_t kind = mov_number ( in + at + 4, 4 );

		if ( size < 8 || at + size > room )
			break;

		if ( kind == mov_name ( "esds" ) )
			mov_esds ( in + at + 8, size - 8, track );

		if ( kind == mov_name ( "wave" ) && depth < 2 )
			mov_sound_boxes ( in + at + 8, 0, size - 8, track, depth + 1 );

		if ( kind == mov_name ( "mp4a" ) && depth > 0 && size > 36 )
			mov_sound_boxes ( in + at, 36, size, track, depth + 1 );

		at += size;
	}
}

uint32_t media::mov_movie_scale ( const uint8_t* data, int64_t size ) {
	for ( int64_t at = 0; at + 8 <= size; ) {
		int64_t length = mov_number ( data + at, 4 );
		uint32_t kind = mov_number ( data + at + 4, 4 );

		if ( length == 1 && at + 16 <= size )
			length = static_cast < int64_t > ( mov_number ( data + at + 8, 4 ) ) << 32 | mov_number ( data + at + 12, 4 );

		if ( length < 8 || at + length > size )
			return 0;

		if ( kind == mov_name ( "moov" ) ) {
			for ( int64_t inner = at + 8; inner + 8 <= at + length; ) {
				int64_t box = mov_number ( data + inner, 4 );

				if ( box < 8 || inner + box > at + length )
					return 0;

				if ( mov_number ( data + inner + 4, 4 ) == mov_name ( "mvhd" ) && box >= 32 )
					return mov_number ( data + inner + 8 + ( data [ inner + 8 ] == 1 ? 20 : 12 ), 4 );

				inner += box;
			}
		}

		at += length;
	}

	return 0;
}

void media::mov_trim ( sound& audio, const mov_track& track, uint32_t movie_scale ) {
	int32_t channels = audio.channels;
	int64_t total = audio.samples.count ( ) / channels;
	int64_t begin = track.scale ? track.edit_start * audio.rate / track.scale : 0;
	int64_t length = track.edit_length >= 0 && movie_scale ? track.edit_length * audio.rate / movie_scale : total;

	begin = base::clamp < int64_t > ( begin, 0, total );
	length = base::clamp < int64_t > ( length, 0, total - begin );

	if ( begin )
		base::copy ( audio.samples.data ( ), audio.samples.data ( ) + begin * channels, static_cast < size_t > ( length * channels ) * sizeof ( float ) );

	audio.samples.resize ( static_cast < int32_t > ( length * channels ) );
}

bool media::mov_coded_sound ( const uint8_t* data, int64_t size, const mov_track& track, uint32_t movie_scale, sound& out ) {
	base::list < const uint8_t* > packets;
	base::list < int32_t > sizes;
	base::list < uint8_t > joined;
	int32_t sample = 0;
	bool layered = track.sound_object == 0x69 || track.sound_object == 0x6B;

	for ( int32_t chunk = 0; chunk < track.chunks.count ( ); chunk++ ) {
		uint32_t each = 1;
		uint64_t at = track.chunks [ chunk ];

		for ( int32_t run = 0; run + 1 < track.runs.count ( ); run += 2 )
			if ( track.runs [ run ] <= static_cast < uint32_t > ( chunk + 1 ) )
				each = track.runs [ run + 1 ];

		for ( uint32_t i = 0; i < each; i++ ) {
			uint32_t bytes = track.same_size ? track.same_size : sample < track.sizes.count ( ) ? track.sizes [ sample ] : 0;

			if ( bytes == 0 || at + bytes > static_cast < uint64_t > ( size ) )
				break;

			packets.push ( data + at );
			sizes.push ( static_cast < int32_t > ( bytes ) );

			for ( uint32_t b = 0; layered && b < bytes; b++ )
				joined.push ( data [ at + b ] );

			at += bytes;
			sample++;
		}
	}

	bool read = layered ? mp3_read ( joined.data ( ), joined.count ( ), out ) : aac_packets ( track.sound_setup.data ( ), track.sound_setup.count ( ), packets, sizes, out );

	if ( read )
		mov_trim ( out, track, movie_scale );

	return read && !out.samples.empty ( );
}

void media::mov_walk ( const uint8_t* data, int64_t from, int64_t to, base::list < mov_track >& tracks, int32_t depth ) {
	for ( int64_t at = from; at + 8 <= to; ) {
		int64_t length = mov_number ( data + at, 4 );
		uint32_t kind = mov_number ( data + at + 4, 4 );
		int64_t body = at + 8;

		if ( length == 1 && at + 16 <= to ) {
			length = static_cast < int64_t > ( mov_number ( data + at + 8, 4 ) ) << 32 | mov_number ( data + at + 12, 4 );
			body = at + 16;
		} else if ( length == 0 ) {
			length = to - at;
		}

		if ( length < 8 || at + length > to )
			break;

		int64_t end = at + length;
		int64_t room = end - body;

		if ( kind == mov_name ( "trak" ) )
			tracks.emplace ( );

		if ( depth < 8 && ( kind == mov_name ( "moov" ) || kind == mov_name ( "trak" ) || kind == mov_name ( "mdia" ) || kind == mov_name ( "minf" ) || kind == mov_name ( "stbl" ) || kind == mov_name ( "edts" ) ) )
			mov_walk ( data, body, end, tracks, depth + 1 );

		if ( !tracks.empty ( ) ) {
			mov_track& track = tracks.back ( );
			const uint8_t* in = data + body;

			if ( kind == mov_name ( "hdlr" ) && room >= 12 && mov_number ( in + 4, 4 ) != mov_name ( "dhlr" ) && track.handler == 0 )
				track.handler = mov_number ( in + 8, 4 );

			if ( kind == mov_name ( "mdhd" ) && room >= 24 )
				track.scale = mov_number ( in + ( in [ 0 ] == 1 ? 20 : 12 ), 4 );

			if ( kind == mov_name ( "stsd" ) && room >= 44 ) {
				track.format = mov_number ( in + 12, 4 );
				track.width = static_cast < int32_t > ( mov_number ( in + 40, 2 ) );
				track.height = static_cast < int32_t > ( mov_number ( in + 42, 2 ) );
				track.channels = static_cast < int32_t > ( mov_number ( in + 32, 2 ) );
				track.bits = static_cast < int32_t > ( mov_number ( in + 34, 2 ) );
				track.sound_rate = static_cast < int32_t > ( mov_number ( in + 40, 2 ) );

				if ( track.format == mov_name ( "mp4a" ) ) {
					int32_t version = static_cast < int32_t > ( mov_number ( in + 24, 2 ) );

					mov_sound_boxes ( in, 44 + ( version == 1 ? 16 : version == 2 ? 36 : 0 ), room, track, 0 );
				}

				bool hevc = track.format == mov_name ( "hvc1" ) || track.format == mov_name ( "hev1" );
				bool av1 = track.format == mov_name ( "av01" );

				for ( int64_t inner = 94; ( track.format == mov_name ( "avc1" ) || hevc || av1 ) && inner + 8 <= room; ) {
					int64_t size = mov_number ( in + inner, 4 );

					if ( size < 8 || inner + size > room )
						break;

					bool wanted = mov_number ( in + inner + 4, 4 ) == mov_name ( av1 ? "av1C" : hevc ? "hvcC" : "avcC" ) && track.setup.empty ( );

					for ( int64_t i = 8; wanted && i < size; i++ )
						track.setup.push ( in [ inner + i ] );

					inner += size;
				}
			}

			if ( kind == mov_name ( "stts" ) && room >= 16 )
				track.delta = mov_number ( in + 12, 4 );

			if ( kind == mov_name ( "elst" ) && room >= 8 ) {
				bool wide = in [ 0 ] == 1;
				int32_t entry = wide ? 20 : 12;

				for ( uint32_t i = 0; i < mov_number ( in + 4, 4 ) && 8 + static_cast < int64_t > ( i + 1 ) * entry <= room; i++ ) {
					const uint8_t* at = in + 8 + i * entry;
					int64_t length = wide ? static_cast < int64_t > ( mov_number ( at, 4 ) ) << 32 | mov_number ( at + 4, 4 ) : mov_number ( at, 4 );
					int64_t start = wide ? static_cast < int64_t > ( static_cast < uint64_t > ( mov_number ( at + 8, 4 ) ) << 32 | mov_number ( at + 12, 4 ) ) : static_cast < int32_t > ( mov_number ( at + 4, 4 ) );

					if ( start >= 0 ) {
						track.edit_start = start;
						track.edit_length = length;

						break;
					}
				}
			}

			for ( uint32_t i = 0; kind == mov_name ( "stsc" ) && room >= 8 && i < mov_number ( in + 4, 4 ) && 8 + ( i + 1 ) * 12 <= room; i++ ) {
				track.runs.push ( mov_number ( in + 8 + i * 12, 4 ) );
				track.runs.push ( mov_number ( in + 12 + i * 12, 4 ) );
			}

			if ( kind == mov_name ( "stsz" ) && room >= 12 ) {
				track.same_size = mov_number ( in + 4, 4 );

				for ( uint32_t i = 0; track.same_size == 0 && i < mov_number ( in + 8, 4 ) && 12 + ( i + 1 ) * 4 <= room; i++ )
					track.sizes.push ( mov_number ( in + 12 + i * 4, 4 ) );
			}

			for ( uint32_t i = 0; kind == mov_name ( "stco" ) && room >= 8 && i < mov_number ( in + 4, 4 ) && 8 + ( i + 1 ) * 4 <= room; i++ )
				track.chunks.push ( mov_number ( in + 8 + i * 4, 4 ) );

			for ( uint32_t i = 0; kind == mov_name ( "co64" ) && room >= 8 && i < mov_number ( in + 4, 4 ) && 8 + ( i + 1 ) * 8 <= room; i++ )
				track.chunks.push ( static_cast < uint64_t > ( mov_number ( in + 8 + i * 8, 4 ) ) << 32 | mov_number ( in + 12 + i * 8, 4 ) );
		}

		at = end;
	}
}

bool media::mov_read ( film& into ) {
	const uint8_t* data = into.file.data ( );
	int64_t size = into.file.count ( );
	base::list < mov_track > tracks;
	bool seen = false;

	into.frames.clear ( );
	into.setup.clear ( );
	into.audio = sound ( );
	into.audio.samples.clear ( );
	into.width = 0;
	into.height = 0;
	into.raw = false;
	into.prores = false;
	into.vc3 = false;
	into.hevc = false;
	into.av1 = false;

	if ( !mov_is ( data, size ) )
		return false;

	mov_walk ( data, 0, size, tracks, 0 );

	uint32_t movie_scale = mov_movie_scale ( data, size );

	for ( const mov_track& track : tracks ) {
		bool hevc = ( track.format == mov_name ( "hvc1" ) || track.format == mov_name ( "hev1" ) ) && !track.setup.empty ( );
		bool av1 = track.format == mov_name ( "av01" ) && !track.setup.empty ( );
		bool coded = ( track.format == mov_name ( "avc1" ) && !track.setup.empty ( ) ) || hevc || av1;
		bool prores = prores_profile ( track.format ) >= 0;
		bool vc3 = track.format == mov_name ( "AVdn" ) || track.format == mov_name ( "AVdh" );
		bool pictures = track.handler == mov_name ( "vide" ) && ( coded || prores || vc3 || track.format == mov_name ( "jpeg" ) || track.format == mov_name ( "mjpa" ) || track.format == mov_name ( "MJPG" ) || track.format == mov_name ( "mjpg" ) );
		bool sounds = track.handler == mov_name ( "soun" ) && ( track.format == mov_name ( "sowt" ) || track.format == mov_name ( "twos" ) ) && track.bits == 16 && track.channels >= 1 && track.channels <= 16;
		int32_t sample = 0;
		bool layered = track.sound_object == 0x69 || track.sound_object == 0x6B;
		bool coded_sound = track.handler == mov_name ( "soun" ) && track.format == mov_name ( "mp4a" ) && ( layered || ( ( track.sound_object == 0x40 || track.sound_object == 0x67 ) && !track.sound_setup.empty ( ) ) );

		if ( coded_sound ) {
			if ( into.audio.samples.empty ( ) && !mov_coded_sound ( data, size, track, movie_scale, into.audio ) )
				into.audio = sound ( );

			continue;
		}

		if ( ( !pictures || seen ) && ( !sounds || !into.audio.samples.empty ( ) ) )
			continue;

		if ( pictures && ( track.scale == 0 || track.delta == 0 || track.width < 1 || track.height < 1 ) )
			continue;

		for ( int32_t chunk = 0; chunk < track.chunks.count ( ); chunk++ ) {
			uint32_t each = 1;
			uint64_t at = track.chunks [ chunk ];

			for ( int32_t run = 0; run + 1 < track.runs.count ( ); run += 2 )
				if ( track.runs [ run ] <= static_cast < uint32_t > ( chunk + 1 ) )
					each = track.runs [ run + 1 ];

			if ( sounds ) {
				uint64_t bytes = static_cast < uint64_t > ( each ) * static_cast < uint64_t > ( track.channels ) * 2;

				if ( at + bytes > static_cast < uint64_t > ( size ) )
					break;

				for ( uint64_t i = 0; i + 1 < bytes; i += 2 ) {
					const uint8_t* pair = data + at + i;
					int16_t value = static_cast < int16_t > ( track.format == mov_name ( "sowt" ) ? pair [ 0 ] | pair [ 1 ] << 8 : pair [ 1 ] | pair [ 0 ] << 8 );

					into.audio.samples.push ( static_cast < float > ( value ) / 32768.0f );
				}

				continue;
			}

			for ( uint32_t i = 0; i < each; i++ ) {
				uint32_t bytes = track.same_size ? track.same_size : sample < track.sizes.count ( ) ? track.sizes [ sample ] : 0;

				if ( bytes == 0 || at + bytes > static_cast < uint64_t > ( size ) || at > 0x7FFFFFF0 )
					break;

				film_frame& made = into.frames.emplace ( );

				made.at = static_cast < int32_t > ( at );
				made.size = static_cast < int32_t > ( bytes );
				at += bytes;
				sample++;
			}
		}

		if ( pictures ) {
			seen = true;
			into.prores = prores;
			into.vc3 = vc3;
			into.hevc = hevc;
			into.av1 = av1;
			into.setup = prores || vc3 ? base::list < uint8_t > ( ) : track.setup;
			into.width = track.width;
			into.height = track.height;
			into.rate = static_cast < double > ( track.scale ) / static_cast < double > ( track.delta );
		} else {
			into.audio.channels = track.channels;
			into.audio.rate = track.sound_rate > 0 ? track.sound_rate : static_cast < int32_t > ( track.scale );
		}
	}

	return seen && !into.frames.empty ( );
}