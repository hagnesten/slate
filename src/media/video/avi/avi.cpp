#include "media/video/avi/avi.h"
#include "media/images/jpeg/jpeg.h"
#include "media/video/prores/prores.h"
#include "media/video/vc3/vc3.h"
#include "media/video/avc/avc_decode/avc_decode.h"
#include "media/video/vp8_film/vp8_film.h"
#include "media/video/vp9_film/vp9_film.h"
#include "media/video/hevc/hevc_film/hevc_film.h"
#include "media/video/av1/av1_film/av1_film.h"
#include "base/math/math.h"

void media::avi_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes ) {
	for ( int32_t i = 0; i < bytes; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

void media::avi_tag ( base::list < uint8_t >& out, const char* tag ) {
	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( tag [ i ] ) );
}

void media::avi_patch ( base::list < uint8_t >& out, int32_t at, uint32_t value ) {
	for ( int32_t i = 0; i < 4; i++ )
		out [ at + i ] = static_cast < uint8_t > ( value >> ( i * 8 ) );
}

void media::avi_patch_far ( avi_writer& into, int64_t at, uint32_t value ) {
	uint8_t bytes [ 4 ];

	for ( int32_t i = 0; i < 4; i++ )
		bytes [ i ] = static_cast < uint8_t > ( value >> ( i * 8 ) );

	spill_patch ( into.disk, into.file, at, bytes, 4 );
}

uint32_t media::avi_number ( const uint8_t* at, int32_t bytes ) {
	uint32_t value = 0;

	for ( int32_t i = 0; i < bytes; i++ )
		value |= static_cast < uint32_t > ( at [ i ] ) << ( i * 8 );

	return value;
}

bool media::avi_named ( const uint8_t* at, const char* tag ) {
	return at [ 0 ] == static_cast < uint8_t > ( tag [ 0 ] ) && at [ 1 ] == static_cast < uint8_t > ( tag [ 1 ] ) && at [ 2 ] == static_cast < uint8_t > ( tag [ 2 ] ) && at [ 3 ] == static_cast < uint8_t > ( tag [ 3 ] );
}

void media::avi_begin ( avi_writer& into, int32_t width, int32_t height, double rate, int32_t sound_rate ) {
	base::list < uint8_t >& out = into.file;

	into = avi_writer { };
	into.width = width;
	into.height = height;
	into.rate = rate > 0.0 ? rate : 24.0;
	into.sound_rate = sound_rate;
	avi_tag ( out, "RIFF" );
	avi_put ( out, 0, 4 );
	avi_tag ( out, "AVI " );
	avi_tag ( out, "LIST" );
	avi_put ( out, sound_rate > 0 ? 292 : 192, 4 );
	avi_tag ( out, "hdrl" );
	avi_tag ( out, "avih" );
	avi_put ( out, 56, 4 );
	avi_put ( out, static_cast < uint32_t > ( 1000000.0 / into.rate + 0.5 ), 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0x110, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, sound_rate > 0 ? 2 : 1, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, static_cast < uint32_t > ( width ), 4 );
	avi_put ( out, static_cast < uint32_t > ( height ), 4 );

	for ( int32_t i = 0; i < 4; i++ )
		avi_put ( out, 0, 4 );

	avi_tag ( out, "LIST" );
	avi_put ( out, 116, 4 );
	avi_tag ( out, "strl" );
	avi_tag ( out, "strh" );
	avi_put ( out, 56, 4 );
	avi_tag ( out, "vids" );
	avi_tag ( out, "MJPG" );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 1000, 4 );
	avi_put ( out, static_cast < uint32_t > ( into.rate * 1000.0 + 0.5 ), 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0xFFFFFFFFu, 4 );
	avi_put ( out, 0, 4 );
	avi_put ( out, 0, 2 );
	avi_put ( out, 0, 2 );
	avi_put ( out, static_cast < uint32_t > ( width ), 2 );
	avi_put ( out, static_cast < uint32_t > ( height ), 2 );
	avi_tag ( out, "strf" );
	avi_put ( out, 40, 4 );
	avi_put ( out, 40, 4 );
	avi_put ( out, static_cast < uint32_t > ( width ), 4 );
	avi_put ( out, static_cast < uint32_t > ( height ), 4 );
	avi_put ( out, 1, 2 );
	avi_put ( out, 24, 2 );
	avi_tag ( out, "MJPG" );
	avi_put ( out, static_cast < uint32_t > ( width * height * 3 ), 4 );

	for ( int32_t i = 0; i < 4; i++ )
		avi_put ( out, 0, 4 );

	if ( sound_rate > 0 ) {
		avi_tag ( out, "LIST" );
		avi_put ( out, 92, 4 );
		avi_tag ( out, "strl" );
		avi_tag ( out, "strh" );
		avi_put ( out, 56, 4 );
		avi_tag ( out, "auds" );
		avi_put ( out, 0, 4 );
		avi_put ( out, 0, 4 );
		avi_put ( out, 0, 4 );
		avi_put ( out, 0, 4 );
		avi_put ( out, 4, 4 );
		avi_put ( out, static_cast < uint32_t > ( sound_rate * 4 ), 4 );
		avi_put ( out, 0, 4 );
		avi_put ( out, 0, 4 );
		avi_put ( out, 0, 4 );
		avi_put ( out, 0xFFFFFFFFu, 4 );
		avi_put ( out, 4, 4 );
		avi_put ( out, 0, 4 );
		avi_put ( out, 0, 4 );
		avi_tag ( out, "strf" );
		avi_put ( out, 16, 4 );
		avi_put ( out, 1, 2 );
		avi_put ( out, 2, 2 );
		avi_put ( out, static_cast < uint32_t > ( sound_rate ), 4 );
		avi_put ( out, static_cast < uint32_t > ( sound_rate * 4 ), 4 );
		avi_put ( out, 4, 2 );
		avi_put ( out, 16, 2 );
	}

	into.list_at = out.count ( );
	avi_tag ( out, "LIST" );
	avi_put ( out, 0, 4 );
	avi_tag ( out, "movi" );
}

void media::avi_chunk ( avi_writer& into, const char* tag, const uint8_t* data, int32_t size ) {
	avi_tag ( into.index, tag );
	avi_put ( into.index, 0x10, 4 );
	avi_put ( into.index, static_cast < uint32_t > ( spill_at ( into.disk, into.file ) - into.list_at - 8 ), 4 );
	avi_put ( into.index, static_cast < uint32_t > ( size ), 4 );
	avi_tag ( into.file, tag );
	avi_put ( into.file, static_cast < uint32_t > ( size ), 4 );
	into.file.reserve ( into.file.count ( ) + size + 1 );

	for ( int32_t i = 0; i < size; i++ )
		into.file.push ( data [ i ] );

	if ( size & 1 )
		into.file.push ( 0 );

	into.largest = base::most ( into.largest, size );
	spill_flush ( into.disk, into.file );
}

void media::avi_frame ( avi_writer& into, const uint8_t* jpeg, int32_t size ) {
	avi_chunk ( into, "00dc", jpeg, size );
	into.frames++;
}

void media::avi_sound ( avi_writer& into, const float* stereo, int32_t frames ) {
	base::list < uint8_t > packed;

	if ( into.sound_rate < 1 || frames < 1 )
		return;

	packed.reserve ( frames * 4 );

	for ( int32_t i = 0; i < frames * 2; i++ ) {
		float scaled = base::clamp ( stereo [ i ], -1.0f, 1.0f ) * 32767.0f;

		avi_put ( packed, static_cast < uint32_t > ( static_cast < int32_t > ( scaled < 0.0f ? scaled - 0.5f : scaled + 0.5f ) ), 2 );
	}

	avi_chunk ( into, "01wb", packed.data ( ), packed.count ( ) );
	into.sound_frames += frames;
}

void media::avi_end ( avi_writer& into ) {
	base::list < uint8_t >& out = into.file;
	double seconds = static_cast < double > ( base::most ( into.frames, 1 ) ) / into.rate;

	avi_patch_far ( into, into.list_at + 4, static_cast < uint32_t > ( spill_at ( into.disk, out ) - into.list_at - 8 ) );
	avi_tag ( out, "idx1" );
	avi_put ( out, static_cast < uint32_t > ( into.index.count ( ) ), 4 );

	for ( uint8_t byte : into.index )
		out.push ( byte );

	int64_t total = spill_at ( into.disk, out );

	avi_patch_far ( into, 4, static_cast < uint32_t > ( total - 8 ) );
	avi_patch_far ( into, 36, static_cast < uint32_t > ( static_cast < double > ( total ) / seconds ) );
	avi_patch_far ( into, 48, static_cast < uint32_t > ( into.frames ) );
	avi_patch_far ( into, 60, static_cast < uint32_t > ( into.largest ) );
	avi_patch_far ( into, 140, static_cast < uint32_t > ( into.frames ) );
	avi_patch_far ( into, 144, static_cast < uint32_t > ( into.largest ) );

	if ( into.sound_rate > 0 ) {
		avi_patch_far ( into, 264, static_cast < uint32_t > ( into.sound_frames ) );
		avi_patch_far ( into, 268, static_cast < uint32_t > ( into.largest ) );
	}

	into.index = base::list < uint8_t > ( );
}

bool media::avi_is ( const uint8_t* data, int64_t size ) {
	return size > 12 && avi_named ( data, "RIFF" ) && avi_named ( data + 8, "AVI " );
}

void media::avi_walk ( film& into, int64_t from, int64_t to, int32_t video, int32_t audio, int32_t audio_block, int32_t audio_bits, base::list < uint8_t >& heard ) {
	const uint8_t* data = into.file.data ( );

	for ( int64_t at = from; at + 8 <= to; ) {
		int64_t length = avi_number ( data + at + 4, 4 );
		int64_t end = base::least ( at + 8 + length, to );

		if ( avi_named ( data + at, "LIST" ) ) {
			avi_walk ( into, at + 12, end, video, audio, audio_block, audio_bits, heard );
		} else if ( data [ at ] >= '0' && data [ at ] <= '9' && data [ at + 1 ] >= '0' && data [ at + 1 ] <= '9' ) {
			int32_t stream = ( data [ at ] - '0' ) * 10 + ( data [ at + 1 ] - '0' );

			if ( stream == video && data [ at + 2 ] == 'd' ) {
				film_frame& made = into.frames.emplace ( );

				made.at = static_cast < int32_t > ( at + 8 );
				made.size = static_cast < int32_t > ( end - at - 8 );
			}

			if ( stream == audio && data [ at + 2 ] == 'w' )
				for ( int64_t i = at + 8; i < end; i++ )
					heard.push ( data [ i ] );
		}

		at += 8 + length + ( length & 1 );
	}
}

bool media::avi_read ( film& into ) {
	const uint8_t* data = into.file.data ( );
	int64_t size = into.file.count ( );
	int32_t video = -1;
	int32_t audio = -1;
	int32_t stream = 0;
	int32_t audio_block = 0;
	int32_t audio_bits = 0;
	int64_t movie_from = 0;
	int64_t movie_to = 0;
	bool known = true;
	base::list < uint8_t > heard;

	into.frames.clear ( );
	into.audio = sound ( );
	into.audio.samples.clear ( );
	into.width = 0;
	into.height = 0;

	if ( !avi_is ( data, size ) )
		return false;

	for ( int64_t at = 12; at + 12 <= size; ) {
		int64_t length = avi_number ( data + at + 4, 4 );
		int64_t end = base::least ( at + 8 + length, size );

		if ( avi_named ( data + at, "LIST" ) && avi_named ( data + at + 8, "movi" ) ) {
			movie_from = at + 12;
			movie_to = end;
		}

		for ( int64_t in = at + 12; avi_named ( data + at, "LIST" ) && avi_named ( data + at + 8, "hdrl" ) && in + 12 <= end; ) {
			int64_t inner = avi_number ( data + in + 4, 4 );
			int64_t inner_end = base::least ( in + 8 + inner, end );
			bool pictures = false;
			bool sounds = false;
			bool listed = avi_named ( data + in, "LIST" ) && avi_named ( data + in + 8, "strl" );

			for ( int64_t part = in + 12; listed && part + 8 <= inner_end; ) {
				int64_t room = avi_number ( data + part + 4, 4 );
				const uint8_t* body = data + part + 8;

				if ( part + 8 + room > inner_end )
					break;

				if ( avi_named ( data + part, "strh" ) && room >= 48 ) {
					pictures = avi_named ( body, "vids" );
					sounds = avi_named ( body, "auds" );

					if ( pictures && video < 0 && avi_number ( body + 20, 4 ) > 0 )
						into.rate = static_cast < double > ( avi_number ( body + 24, 4 ) ) / static_cast < double > ( avi_number ( body + 20, 4 ) );
				}

				if ( avi_named ( data + part, "strf" ) && pictures && room >= 40 && video < 0 ) {
					int32_t tall = static_cast < int32_t > ( avi_number ( body + 8, 4 ) );

					video = stream;
					into.width = static_cast < int32_t > ( avi_number ( body + 4, 4 ) );
					into.height = tall < 0 ? -tall : tall;
					into.upright = tall < 0;
					into.bits = static_cast < int32_t > ( avi_number ( body + 14, 2 ) );
					into.raw = avi_number ( body + 16, 4 ) == 0;
					known = into.raw ? into.bits == 24 || into.bits == 32 : avi_named ( body + 16, "MJPG" ) || avi_named ( body + 16, "mjpg" );
				}

				if ( avi_named ( data + part, "strf" ) && sounds && room >= 16 && audio < 0 && avi_number ( body, 2 ) == 1 ) {
					audio = stream;
					into.audio.channels = static_cast < int32_t > ( avi_number ( body + 2, 2 ) );
					into.audio.rate = static_cast < int32_t > ( avi_number ( body + 4, 4 ) );
					audio_block = static_cast < int32_t > ( avi_number ( body + 12, 2 ) );
					audio_bits = static_cast < int32_t > ( avi_number ( body + 14, 2 ) );
				}

				part += 8 + room + ( room & 1 );
			}

			if ( listed )
				stream++;

			in += 8 + inner + ( inner & 1 );
		}

		at += 8 + length + ( length & 1 );
	}

	if ( video < 0 || !known || into.width < 1 || into.height < 1 || into.width > 32768 || into.height > 32768 || into.rate <= 0.0 || movie_to <= movie_from )
		return false;

	bool heard_fine = audio >= 0 && into.audio.channels >= 1 && into.audio.channels <= 16 && into.audio.rate > 0 && ( audio_bits == 8 || audio_bits == 16 || audio_bits == 24 ) && audio_block >= into.audio.channels * audio_bits / 8;

	avi_walk ( into, movie_from, movie_to, video, heard_fine ? audio : -1, audio_block, audio_bits, heard );

	if ( heard_fine ) {
		int32_t wide = audio_bits / 8;
		int32_t frames = heard.count ( ) / audio_block;

		into.audio.samples.resize ( frames * into.audio.channels );

		for ( int32_t i = 0; i < frames; i++ )
			for ( int32_t c = 0; c < into.audio.channels; c++ ) {
				const uint8_t* at = heard.data ( ) + i * audio_block + c * wide;
				float value = 0.0f;

				if ( audio_bits == 8 )
					value = ( static_cast < float > ( at [ 0 ] ) - 128.0f ) / 128.0f;
				else if ( audio_bits == 16 )
					value = static_cast < float > ( static_cast < int16_t > ( avi_number ( at, 2 ) ) ) / 32768.0f;
				else
					value = static_cast < float > ( static_cast < int32_t > ( avi_number ( at, 3 ) << 8 ) >> 8 ) / 8388608.0f;

				into.audio.samples [ i * into.audio.channels + c ] = value;
			}
	}

	return !into.frames.empty ( );
}

bool media::film_picture ( const film& from, int32_t index, picture& out ) {
	index = base::clamp ( index, 0, from.frames.count ( ) - 1 );

	while ( index > 0 && from.frames [ index ].size == 0 )
		index--;

	if ( from.frames.empty ( ) )
		return false;

	const film_frame& frame = from.frames [ index ];
	const uint8_t* data = from.file.data ( ) + frame.at;

	if ( from.prores ) {
		prores_frame planes;

		if ( !prores_read ( data, frame.size, planes ) )
			return false;

		prores_picture ( planes, out );

		return true;
	}

	if ( from.vc3 ) {
		vc3_frame planes;

		if ( !vc3_read ( data, frame.size, planes ) )
			return false;

		vc3_picture ( planes, out );

		return true;
	}

	if ( from.vp8 )
		return vp8_film_picture ( from, index, out );

	if ( from.vp9 )
		return vp9_film_picture ( from, index, out );

	if ( from.hevc )
		return hevc_film_picture ( from, index, out );

	if ( from.av1 )
		return av1_film_picture ( from, index, out );

	if ( !from.setup.empty ( ) )
		return avc_film_picture ( from, index, out );

	if ( !from.raw )
		return jpeg_read ( data, frame.size, out );

	int32_t parts = from.bits / 8;
	int32_t stride = ( from.width * parts + 3 ) / 4 * 4;

	if ( frame.size < stride * from.height )
		return false;

	out.width = from.width;
	out.height = from.height;
	out.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t y = 0; y < from.height; y++ ) {
		const uint8_t* row = data + ( from.upright ? y : from.height - 1 - y ) * stride;

		for ( int32_t x = 0; x < from.width; x++ ) {
			uint8_t* pixel = out.rgba.data ( ) + ( y * from.width + x ) * 4;

			pixel [ 0 ] = row [ x * parts + 2 ];
			pixel [ 1 ] = row [ x * parts + 1 ];
			pixel [ 2 ] = row [ x * parts ];
			pixel [ 3 ] = from.clear && parts == 4 ? row [ x * parts + 3 ] : 255;
		}
	}

	return true;
}