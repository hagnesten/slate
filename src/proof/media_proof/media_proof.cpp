#include "proof/media_proof/media_proof.h"
#include "media/pack/deflate/deflate.h"
#include "media/images/png/png.h"
#include "media/images/gif/gif.h"
#include "media/video/mov/mov.h"
#include "media/sound/flac/flac.h"
#include "media/video/mkv/mkv.h"
#include "media/images/gif_read/gif_read.h"
#include "media/images/tiff/tiff.h"
#include "media/images/exr/exr.h"
#include "media/images/psd/psd.h"
#include "media/images/webp/webp.h"
#include "media/video/avc/avc_decode/avc_decode.h"
#include "media/video/avc/avc_frames/avc_frames.h"
#include "host/vdec/vdec.h"
#include "base/math/math.h"
#include "draw/type/type.h"
#include "base/memory/memory.h"
#include "host/files/files.h"
#include "proof/matte_proof/matte_proof.h"

bool proof::checksums_match_published_values ( ) {
	const uint8_t* digits = reinterpret_cast < const uint8_t* > ( "123456789" );
	const uint8_t* word = reinterpret_cast < const uint8_t* > ( "Wikipedia" );

	return media::crc32 ( digits, 9 ) == 0xCBF43926u && media::adler32 ( word, 9 ) == 0x11E60398u;
}

bool proof::deflate_round_trips ( ) {
	base::list < uint8_t > plain;
	base::list < uint8_t > packed;
	base::list < uint8_t > back;
	uint32_t seed = 12345;

	for ( int32_t i = 0; i < 200000; i++ ) {
		seed = seed * 1664525u + 1013904223u;
		plain.push ( i % 97 < 60 ? static_cast < uint8_t > ( i % 13 ) : static_cast < uint8_t > ( seed >> 24 ) );
	}

	media::zlib_pack ( plain.data ( ), plain.count ( ), packed );

	if ( packed.count ( ) >= plain.count ( ) )
		return false;

	if ( !media::zlib_unpack ( packed.data ( ), packed.count ( ), back ) )
		return false;

	if ( back.count ( ) != plain.count ( ) || !base::same ( back.data ( ), plain.data ( ), static_cast < size_t > ( plain.count ( ) ) ) )
		return false;

	packed.clear ( );
	back.clear ( );
	media::zlib_pack ( plain.data ( ), 0, packed );

	return media::zlib_unpack ( packed.data ( ), packed.count ( ), back ) && back.count ( ) == 0;
}

bool proof::inflate_rejects_damage ( ) {
	base::list < uint8_t > plain;
	base::list < uint8_t > packed;
	base::list < uint8_t > back;

	for ( int32_t i = 0; i < 5000; i++ )
		plain.push ( static_cast < uint8_t > ( ( i * 7 ) ^ ( i >> 3 ) ) );

	media::zlib_pack ( plain.data ( ), plain.count ( ), packed );
	packed [ packed.count ( ) / 2 ] ^= 0x55;

	if ( media::zlib_unpack ( packed.data ( ), packed.count ( ), back ) )
		return false;

	back.clear ( );

	return !media::zlib_unpack ( packed.data ( ), 3, back );
}

bool proof::png_round_trips ( ) {
	media::picture made;
	media::picture read;
	base::list < uint8_t > file;

	made.width = 37;
	made.height = 19;
	made.rgba.resize ( 37 * 19 * 4 );

	for ( int32_t i = 0; i < 37 * 19 * 4; i++ )
		made.rgba [ i ] = static_cast < uint8_t > ( i * 31 + ( i >> 5 ) );

	if ( !media::png_write ( made, true, file ) || !media::png_read ( file.data ( ), file.count ( ), read ) )
		return false;

	if ( read.width != 37 || read.height != 19 || !base::same ( read.rgba.data ( ), made.rgba.data ( ), 37 * 19 * 4 ) )
		return false;

	file.clear ( );

	if ( !media::png_write ( made, false, file ) || !media::png_read ( file.data ( ), file.count ( ), read ) )
		return false;

	for ( int32_t i = 0; i < 37 * 19; i++ )
		if ( read.rgba [ i * 4 ] != made.rgba [ i * 4 ] || read.rgba [ i * 4 + 2 ] != made.rgba [ i * 4 + 2 ] || read.rgba [ i * 4 + 3 ] != 255 )
			return false;

	file [ 0 ] = 0;

	return !media::png_read ( file.data ( ), file.count ( ), read );
}

bool proof::gif_frames_parse_back ( ) {
	media::gif_writer film;
	base::list < uint32_t > pixels;
	int32_t pictures = 0;
	int32_t second_wide = 0;
	int32_t second_tall = 0;

	pixels.resize ( 64 * 48 );
	media::gif_begin ( film, 64, 48 );

	for ( int32_t frame = 0; frame < 3; frame++ ) {
		for ( int32_t i = 0; i < 64 * 48; i++ )
			pixels [ i ] = 0xFF000000u | static_cast < uint32_t > ( ( i % 64 ) * 4 ) << 16 | static_cast < uint32_t > ( ( i / 64 ) * 5 ) << 8;

		for ( int32_t y = 10; y < 20 && frame > 0; y++ )
			for ( int32_t x = 20 + frame; x < 30 + frame; x++ )
				pixels [ y * 64 + x ] = 0xFFE6C34Au;

		media::gif_frame ( film, pixels.data ( ), 3 );
	}

	media::gif_end ( film );

	const base::list < uint8_t >& file = film.file;
	int32_t at = 13;

	if ( file.count ( ) < 40 || file [ 0 ] != 'G' || file [ 4 ] != '9' || file [ 6 ] != 64 || file [ 8 ] != 48 || file [ file.count ( ) - 1 ] != 0x3B )
		return false;

	while ( at < file.count ( ) - 1 ) {
		if ( file [ at ] == 0x21 ) {
			at += 2;

			while ( at < file.count ( ) && file [ at ] != 0 )
				at += file [ at ] + 1;

			at++;
		} else if ( file [ at ] == 0x2C ) {
			pictures++;

			if ( pictures == 2 ) {
				second_wide = file [ at + 5 ] | ( file [ at + 6 ] << 8 );
				second_tall = file [ at + 7 ] | ( file [ at + 8 ] << 8 );
			}

			at += 10 + 768 + 1;

			while ( at < file.count ( ) && file [ at ] != 0 )
				at += file [ at ] + 1;

			at++;
		} else {
			return false;
		}
	}

	return pictures == 3 && at == file.count ( ) - 1 && second_wide == 10 && second_tall == 10;
}

bool proof::fonts_load_and_rasterize ( ) {
	if ( !draw::type_load ( ) )
		return false;

	draw::surface page;

	draw::surface_size ( page, 200, 40 );
	draw::clear ( page, draw::from_hex ( 0x000000 ) );

	float wide = draw::type_measure ( "Slate", draw::type_role::BODY, 1.0f );
	float drawn = draw::type_draw ( page, "Slate", draw::type_role::BODY, 8.0f, 20.0f, draw::from_hex ( 0xFFFFFF ), 1.0f );
	int32_t lit = 0;

	for ( int32_t i = 0; i < 200 * 40; i++ )
		if ( ( page.pixels [ i ] & 0xFF ) > 128 )
			lit++;

	return wide > 10.0f && wide < 80.0f && drawn > 0.0f && lit > 40 && lit < 2000;
}

void proof::jpeg_scene ( media::picture& out, int32_t width, int32_t height ) {
	out.width = width;
	out.height = height;
	out.rgba.resize ( width * height * 4 );

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ ) {
			uint8_t* pixel = out.rgba.data ( ) + ( y * width + x ) * 4;
			bool card = x > width / 4 && x < width / 2 && y > height / 3 && y < height * 2 / 3;
			bool disc = ( x - width * 3 / 4 ) * ( x - width * 3 / 4 ) + ( y - height / 2 ) * ( y - height / 2 ) < height * height / 16;

			pixel [ 0 ] = static_cast < uint8_t > ( card ? 230 : disc ? 40 : x * 255 / width );
			pixel [ 1 ] = static_cast < uint8_t > ( card ? 195 : disc ? 90 : y * 255 / height );
			pixel [ 2 ] = static_cast < uint8_t > ( card ? 74 : disc ? 200 : 255 - ( x + y ) * 255 / ( width + height ) );
			pixel [ 3 ] = 255;
		}
}

int32_t proof::jpeg_gap ( const media::picture& a, const media::picture& b ) {
	int64_t sum = 0;

	if ( a.width != b.width || a.height != b.height || a.rgba.count ( ) != b.rgba.count ( ) || a.width < 1 )
		return -1;

	for ( int32_t i = 0; i < a.width * a.height; i++ )
		for ( int32_t k = 0; k < 3; k++ ) {
			int32_t apart = a.rgba [ i * 4 + k ] - b.rgba [ i * 4 + k ];

			sum += apart < 0 ? -apart : apart;
		}

	return static_cast < int32_t > ( sum * 100 / ( a.width * a.height * 3 ) );
}

bool proof::jpeg_round_trips ( ) {
	media::picture made;
	media::picture flat;
	media::picture read;
	media::jpeg_choice fine;
	media::jpeg_choice usual;
	media::jpeg_choice rough;
	base::list < uint8_t > fine_file;
	base::list < uint8_t > usual_file;
	base::list < uint8_t > rough_file;
	base::list < uint8_t > flat_file;

	jpeg_scene ( made, 67, 45 );
	fine.quality = 96;
	fine.half_color = false;
	usual.quality = 90;
	rough.quality = 35;

	if ( !media::jpeg_write ( made, fine, fine_file ) || !media::jpeg_write ( made, usual, usual_file ) || !media::jpeg_write ( made, rough, rough_file ) )
		return false;

	bool framed = fine_file [ 0 ] == 0xFF && fine_file [ 1 ] == 0xD8 && fine_file [ fine_file.count ( ) - 2 ] == 0xFF && fine_file [ fine_file.count ( ) - 1 ] == 0xD9 && media::jpeg_is ( fine_file.data ( ), fine_file.count ( ) );
	bool smaller = rough_file.count ( ) < usual_file.count ( ) && usual_file.count ( ) < fine_file.count ( ) && fine_file.count ( ) < 67 * 45 * 3;
	int32_t fine_gap = media::jpeg_read ( fine_file.data ( ), fine_file.count ( ), read ) ? jpeg_gap ( made, read ) : -1;
	int32_t usual_gap = media::jpeg_read ( usual_file.data ( ), usual_file.count ( ), read ) ? jpeg_gap ( made, read ) : -1;
	int32_t rough_gap = media::jpeg_read ( rough_file.data ( ), rough_file.count ( ), read ) ? jpeg_gap ( made, read ) : -1;
	bool close = fine_gap >= 0 && fine_gap < 250 && usual_gap >= fine_gap && usual_gap < 500 && rough_gap >= usual_gap && rough_gap < 1200;

	flat.width = 16;
	flat.height = 16;
	flat.rgba.resize ( 16 * 16 * 4 );

	for ( int32_t i = 0; i < 16 * 16 * 4; i++ )
		flat.rgba [ i ] = i % 4 == 3 ? 255 : 100;

	bool even = media::jpeg_write ( flat, usual, flat_file ) && media::jpeg_read ( flat_file.data ( ), flat_file.count ( ), read ) && read.width == 16;

	for ( int32_t i = 0; even && i < 16 * 16 * 4; i++ )
		even = i % 4 == 3 ? read.rgba [ i ] == 255 : read.rgba [ i ] >= 99 && read.rgba [ i ] <= 101;

	return framed && smaller && close && even;
}

bool proof::jpeg_progressive_matches_baseline ( ) {
	bool same = true;

	for ( int32_t round = 0; round < 4 && same; round++ ) {
		media::picture made;
		media::picture plain;
		media::picture layered;
		media::picture marked;
		media::jpeg_choice choice;
		base::list < uint8_t > plain_file;
		base::list < uint8_t > layered_file;
		base::list < uint8_t > marked_file;
		bool has_frame = false;
		bool has_restart = false;

		jpeg_scene ( made, round < 2 ? 67 : 130, round < 2 ? 45 : 71 );
		choice.quality = round % 2 ? 97 : 80;
		choice.half_color = round % 2 == 0;
		media::jpeg_write ( made, choice, plain_file );
		choice.progressive = true;
		media::jpeg_write ( made, choice, layered_file );
		choice.progressive = false;
		choice.restart = 3;
		media::jpeg_write ( made, choice, marked_file );

		for ( int32_t i = 0; i + 1 < layered_file.count ( ) && i < 700; i++ )
			has_frame = has_frame || ( layered_file [ i ] == 0xFF && layered_file [ i + 1 ] == 0xC2 );

		for ( int32_t i = 0; i + 1 < marked_file.count ( ); i++ )
			has_restart = has_restart || ( marked_file [ i ] == 0xFF && marked_file [ i + 1 ] == 0xD1 );

		same = has_frame && has_restart && media::jpeg_read ( plain_file.data ( ), plain_file.count ( ), plain ) && media::jpeg_read ( layered_file.data ( ), layered_file.count ( ), layered ) && media::jpeg_read ( marked_file.data ( ), marked_file.count ( ), marked );
		same = same && jpeg_gap ( plain, layered ) == 0 && base::same ( plain.rgba.data ( ), layered.rgba.data ( ), plain.rgba.count ( ) ) && base::same ( plain.rgba.data ( ), marked.rgba.data ( ), plain.rgba.count ( ) ) && jpeg_gap ( made, plain ) < 600;
	}

	return same;
}

bool proof::avi_round_trips ( ) {
	media::avi_writer made;
	media::film read;
	media::picture frame;
	media::picture back;
	base::list < uint8_t > packed;
	base::list < float > tone;
	bool wrote = true;

	media::avi_begin ( made, 48, 32, 12.5, 8000 );
	tone.resize ( 640 * 2 );

	for ( int32_t i = 0; i < 5; i++ ) {
		jpeg_scene ( frame, 48, 32 );

		for ( int32_t p = 0; p < 48 * 32; p++ )
			frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( i * 50 );

		wrote = wrote && media::jpeg_write ( frame, media::jpeg_choice { }, packed );
		media::avi_frame ( made, packed.data ( ), packed.count ( ) );

		for ( int32_t s = 0; s < 640; s++ ) {
			tone [ s * 2 ] = static_cast < float > ( i ) * 0.125f;
			tone [ s * 2 + 1 ] = -0.25f;
		}

		media::avi_sound ( made, tone.data ( ), 640 );
	}

	media::avi_end ( made );
	read.file = made.file;

	bool parsed = wrote && media::avi_is ( read.file.data ( ), read.file.count ( ) ) && media::avi_read ( read ) && read.width == 48 && read.height == 32 && read.frames.count ( ) == 5 && read.rate == 12.5 && !read.raw;
	bool sized = parsed && media::avi_number ( read.file.data ( ) + 4, 4 ) == static_cast < uint32_t > ( read.file.count ( ) - 8 ) && media::avi_number ( read.file.data ( ) + 48, 4 ) == 5 && media::avi_number ( read.file.data ( ) + 264, 4 ) == 3200;
	bool seen = parsed && media::film_picture ( read, 3, back ) && back.width == 48 && base::absolute ( static_cast < float > ( back.rgba [ ( 16 * 48 + 24 ) * 4 + 1 ] ) - 150.0f ) < 8.0f && media::film_picture ( read, 0, back ) && back.rgba [ ( 16 * 48 + 24 ) * 4 + 1 ] < 8;
	bool heard = parsed && read.audio.rate == 8000 && read.audio.channels == 2 && read.audio.samples.count ( ) == 6400 && base::absolute ( read.audio.samples [ 2 * 1280 + 100 ] - 0.25f ) < 0.001f && base::absolute ( read.audio.samples [ 2 * 1280 + 101 ] + 0.25f ) < 0.001f;

	media::film cut;
	media::film junk;

	cut.file = made.file;
	cut.file.resize ( 300 );
	junk.file.resize ( 64 );

	bool refused = !media::avi_read ( cut ) && !media::avi_read ( junk );

	cut.file = made.file;
	cut.file.resize ( made.file.count ( ) / 2 );

	bool partial = media::avi_read ( cut ) && cut.frames.count ( ) >= 2 && cut.frames.count ( ) < 5;

	return parsed && sized && seen && heard && refused && partial;
}

bool proof::mov_round_trips ( ) {
	media::mov_writer made;
	media::film read;
	media::picture frame;
	media::picture back;
	base::list < uint8_t > packed;
	base::list < float > tone;
	bool wrote = true;

	media::mov_begin ( made, 48, 32, 12.5, 8000, false );
	tone.resize ( 640 * 2 );

	for ( int32_t i = 0; i < 5; i++ ) {
		jpeg_scene ( frame, 48, 32 );

		for ( int32_t p = 0; p < 48 * 32; p++ )
			frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( i * 50 );

		wrote = wrote && media::jpeg_write ( frame, media::jpeg_choice { }, packed );
		media::mov_frame ( made, packed.data ( ), packed.count ( ) );

		for ( int32_t s = 0; s < 640; s++ ) {
			tone [ s * 2 ] = static_cast < float > ( i ) * 0.125f;
			tone [ s * 2 + 1 ] = -0.25f;
		}

		media::mov_sound ( made, tone.data ( ), i == 4 ? 600 : 640 );
	}

	media::mov_end ( made );
	read.file = made.file;

	bool parsed = wrote && made.open.empty ( ) && media::mov_is ( read.file.data ( ), read.file.count ( ) ) && !media::avi_is ( read.file.data ( ), read.file.count ( ) ) && media::mov_read ( read ) && read.width == 48 && read.height == 32 && read.frames.count ( ) == 5 && read.rate == 12.5 && !read.raw;
	uint32_t data_size = media::mov_number ( read.file.data ( ) + 32, 4 );
	bool sized = parsed && media::mov_number ( read.file.data ( ), 4 ) == 20 && media::mov_number ( read.file.data ( ) + 20, 4 ) == 1 && media::mov_number ( read.file.data ( ) + 28, 4 ) == 0 && data_size + 20 + media::mov_number ( read.file.data ( ) + 20 + data_size, 4 ) == static_cast < uint32_t > ( read.file.count ( ) );
	bool seen = parsed && media::film_picture ( read, 3, back ) && back.width == 48 && base::absolute ( static_cast < float > ( back.rgba [ ( 16 * 48 + 24 ) * 4 + 1 ] ) - 150.0f ) < 8.0f && media::film_picture ( read, 0, back ) && back.rgba [ ( 16 * 48 + 24 ) * 4 + 1 ] < 8;
	bool heard = parsed && read.audio.rate == 8000 && read.audio.channels == 2 && read.audio.samples.count ( ) == 6320 && base::absolute ( read.audio.samples [ 2 * 1280 + 100 ] - 0.25f ) < 0.001f && base::absolute ( read.audio.samples [ 2 * 1280 + 101 ] + 0.25f ) < 0.001f;

	media::film cut;
	media::film junk;

	cut.file = made.file;
	cut.file.resize ( made.file.count ( ) - 40 );
	junk.file.resize ( 64 );

	bool refused = !media::mov_read ( cut ) && !media::mov_read ( junk );

	return parsed && sized && seen && heard && refused;
}

bool proof::h264_stream_is_well_formed ( ) {
	media::avc_encoder coder;
	media::mov_writer made;
	media::picture frame;
	base::list < uint8_t > setup;
	base::list < uint8_t > first;
	base::list < uint8_t > second;
	bool clean = true;

	jpeg_scene ( frame, 50, 35 );

	for ( int32_t p = 0; p < 50 * 35; p++ )
		frame.rgba [ p * 4 ] = static_cast < uint8_t > ( p % 3 == 0 ? 0 : 255 );

	media::avc_encode_begin ( coder, 50, 35, 90 );
	media::avc_encode_setup ( coder, setup );
	media::avc_encode_frame ( coder, frame, first );
	media::avc_encode_frame ( coder, frame, second );

	bool sized = coder.width == 50 && coder.height == 36 && coder.width_mbs == 4 && coder.height_mbs == 3 && coder.made == 2 && !coder.last_key;
	bool described = setup.count ( ) > 16 && setup [ 0 ] == 1 && setup [ 1 ] == 100 && setup [ 4 ] == 0xFF && setup [ 5 ] == 0xE1 && setup [ 8 ] == 0x67 && setup [ 8 + setup [ 7 ] ] == 1 && setup [ 11 + setup [ 7 ] ] == 0x68;
	bool framed = first.count ( ) > 16 && media::mov_number ( first.data ( ), 4 ) == static_cast < uint32_t > ( first.count ( ) - 4 ) && first [ 4 ] == 0x65 && second [ 4 ] == 0x61 && second.count ( ) < first.count ( ) / 2;

	for ( int32_t i = 5; i + 2 < first.count ( ); i++ )
		clean = clean && !( first [ i ] == 0 && first [ i + 1 ] == 0 && first [ i + 2 ] < 3 );

	media::mov_begin ( made, coder.width, coder.height, 30.0, 0, true );
	media::mov_coded ( made, setup.data ( ), setup.count ( ) );
	media::mov_frame ( made, first.data ( ), first.count ( ) );
	media::mov_frame ( made, second.data ( ), second.count ( ) );
	media::mov_not_key ( made );
	media::mov_end ( made );

	bool boxed = made.open.empty ( ) && media::mov_number ( made.file.data ( ) + 8, 4 ) == media::mov_name ( "isom" );
	bool named = false;
	bool synced = false;

	for ( int32_t i = 0; i + 16 < made.file.count ( ); i++ ) {
		named = named || ( media::mov_number ( made.file.data ( ) + i, 4 ) == media::mov_name ( "avcC" ) && made.file [ i + 4 ] == 1 && made.file [ i + 5 ] == 100 );
		synced = synced || ( media::mov_number ( made.file.data ( ) + i, 4 ) == media::mov_name ( "stss" ) && media::mov_number ( made.file.data ( ) + i + 8, 4 ) == 1 && media::mov_number ( made.file.data ( ) + i + 12, 4 ) == 1 );
	}

	return sized && described && framed && clean && boxed && named && synced;
}

bool proof::h264_decodes_what_it_encodes ( ) {
	const int32_t qualities [ 4 ] = { 100, 80, 45, 5 };
	media::picture frame;
	media::picture back;
	bool exact = true;
	bool close = true;
	uint32_t seed = 12345;

	frame.width = 77;
	frame.height = 50;
	frame.rgba.resize ( 77 * 50 * 4 );

	for ( int32_t y = 0; y < 50; y++ ) {
		for ( int32_t x = 0; x < 77; x++ ) {
			uint8_t* pixel = frame.rgba.data ( ) + ( y * 77 + x ) * 4;

			seed = seed * 1664525u + 1013904223u;
			pixel [ 0 ] = static_cast < uint8_t > ( x < 30 ? seed >> 24 : x * 3 );
			pixel [ 1 ] = static_cast < uint8_t > ( y < 20 ? seed >> 16 & 255 : y * 5 );
			pixel [ 2 ] = static_cast < uint8_t > ( ( x / 8 + y / 8 ) & 1 ? 240 : 20 );
			pixel [ 3 ] = 255;
		}
	}

	for ( int32_t quality : qualities ) {
		media::avc_encoder coder;
		base::list < uint8_t > setup;
		base::list < uint8_t > sample;
		int64_t gap = 0;

		media::avc_encode_begin ( coder, 77, 50, quality );
		media::avc_encode_setup ( coder, setup );
		media::avc_encode_frame ( coder, frame, sample );
		exact = exact && sample.count ( ) > 8 && avc_matches ( setup, sample, coder );
		close = close && avc_picture_of ( setup, sample, back ) && back.width == 78 && back.height == 50;

		for ( int32_t y = 20; close && y < 50; y++ )
			for ( int32_t x = 32; x < 77; x++ )
				gap += base::absolute ( static_cast < int32_t > ( back.rgba [ ( y * 78 + x ) * 4 + 1 ] ) - static_cast < int32_t > ( frame.rgba [ ( y * 77 + x ) * 4 + 1 ] ) );

		close = close && ( quality < 80 || gap < 30 * 45 * 6 );

		if ( quality == 80 ) {
			base::list < uint8_t > cut = sample;

			cut.resize ( sample.count ( ) / 2 );
			cut [ 3 ] = static_cast < uint8_t > ( cut.count ( ) - 4 );
			cut [ 2 ] = static_cast < uint8_t > ( ( cut.count ( ) - 4 ) >> 8 );
			base::list < uint8_t > short_setup = setup;

			short_setup.resize ( 5 );
			close = close && avc_picture_of ( setup, cut, back ) && !avc_picture_of ( short_setup, sample, back );
		}
	}

	media::avc_encoder moving_coder;
	media::avc_decoder* decoder = new media::avc_decoder ( );
	base::list < uint8_t > moving_setup;
	base::list < uint8_t > moving_sample;
	bool moving = true;
	int32_t key_size = 0;
	int32_t later_size = 0;
	int32_t wide_seen = 0;
	int32_t split_seen = 0;
	int32_t intra8_seen = 0;

	media::avc_encode_begin ( moving_coder, 77, 50, 70 );
	media::avc_encode_setup ( moving_coder, moving_setup );
	moving = media::avc_setup ( *decoder, moving_setup.data ( ), moving_setup.count ( ) );

	for ( int32_t step = 0; step < 6 && moving; step++ ) {
		for ( int32_t p = 0; p < 77 * 50; p++ ) {
			int32_t x = p % 77;
			int32_t y = p / 77;
			bool dot = x > 10 + step * 4 && x < 30 + step * 4 && y > 15 && y < 35;

			frame.rgba [ p * 4 ] = static_cast < uint8_t > ( dot ? 230 : 16 + x );
			frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( dot ? 20 : 32 + y );
			frame.rgba [ p * 4 + 2 ] = static_cast < uint8_t > ( dot ? 40 : 90 );
		}

		media::avc_encode_frame ( moving_coder, frame, moving_sample );
		key_size = step == 0 ? moving_sample.count ( ) : key_size;
		later_size += step > 0 ? moving_sample.count ( ) : 0;
		moving = media::avc_sample ( *decoder, moving_sample.data ( ), moving_sample.count ( ) );

		for ( const media::avc_block& seen : decoder->blocks ) {
			bool split = false;

			for ( int32_t i = 1; !seen.intra && !seen.skip && i < 16; i++ )
				split = split || seen.vectors [ 0 ] [ i ] [ 0 ] != seen.vectors [ 0 ] [ 0 ] [ 0 ] || seen.vectors [ 0 ] [ i ] [ 1 ] != seen.vectors [ 0 ] [ 0 ] [ 1 ];

			wide_seen += seen.wide ? 1 : 0;
			split_seen += split ? 1 : 0;
			intra8_seen += seen.intra && seen.kind == 1 ? 1 : 0;
		}

		const media::avc_decoder& machine = moving_coder.machine [ 0 ];
		int32_t newest = -1;

		for ( int32_t i = 0; i < machine.store.count ( ); i++ )
			if ( machine.store [ i ].used && ( newest < 0 || machine.store [ i ].serial > machine.store [ newest ].serial ) )
				newest = i;

		int32_t own = -1;

		for ( int32_t i = 0; i < decoder->store.count ( ); i++ )
			if ( decoder->store [ i ].used && ( own < 0 || decoder->store [ i ].serial > decoder->store [ own ].serial ) )
				own = i;

		moving = moving && newest >= 0 && own >= 0;

		for ( int32_t c = 0; c < 3 && moving; c++ )
			for ( int32_t i = 0; moving && i < machine.store [ newest ].planes [ c ].count ( ); i++ )
				moving = decoder->store [ own ].planes [ c ] [ i ] == machine.store [ newest ].planes [ c ] [ i ];

		media::avc_release ( *decoder );
	}

	delete decoder;

	base::writer said;

	said.add ( "h264 moving: " ).number ( split_seen ).add ( " split, " ).number ( wide_seen ).add ( " 8x8 transform and " ).number ( intra8_seen ).add ( " 8x8 intra macroblocks\n" );
	host::print ( said.get ( ) );

	return exact && close && moving && later_size < key_size * 3 && split_seen > 0 && wide_seen > 0 && intra8_seen > 0;
}

void proof::avc_test_movie ( int32_t width, int32_t height, int32_t frames, media::film& out, int32_t key_interval, bool steady ) {
	media::avc_encoder* coder = new media::avc_encoder ( );
	media::mov_writer made;
	media::picture frame;
	base::list < uint8_t > setup;
	base::list < media::avc_access > units;

	frame.width = width;
	frame.height = height;
	frame.rgba.resize ( width * height * 4 );
	media::avc_encode_open ( *coder, width, height, 80, true );
	coder->key_interval = key_interval;
	media::avc_encode_setup ( *coder, setup );
	media::mov_begin ( made, coder->width, coder->height, 25.0, 0, true );
	media::mov_coded ( made, setup.data ( ), setup.count ( ) );

	for ( int32_t step = 0; step <= frames; step++ ) {
		units.clear ( );

		if ( step < frames ) {
			for ( int32_t p = 0; p < width * height; p++ ) {
				int32_t x = p % width;
				int32_t y = p / width;
				bool dot = x >= 8 + step * 9 && x < 40 + step * 9 && y >= height / 3 && y < height / 3 + 40;

				if ( steady ) {
					frame.rgba [ p * 4 ] = static_cast < uint8_t > ( dot ? 230 : x * 255 / width );
					frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( dot ? 220 : y * 255 / height );
					frame.rgba [ p * 4 + 2 ] = static_cast < uint8_t > ( dot ? 30 : 90 );
				} else {
					frame.rgba [ p * 4 ] = static_cast < uint8_t > ( dot ? 230 : ( x * 3 + y ) & 255 );
					frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( dot ? 220 : ( x + y * 2 + step * 5 ) & 255 );
					frame.rgba [ p * 4 + 2 ] = static_cast < uint8_t > ( dot ? 30 : ( 90 + ( x ^ y ) ) & 255 );
				}
				frame.rgba [ p * 4 + 3 ] = 255;
			}

			media::avc_encode_push ( *coder, frame, units );
		} else {
			media::avc_encode_flush ( *coder, units );
		}

		for ( const media::avc_access& unit : units ) {
			media::mov_frame_shown ( made, unit.bytes.data ( ), unit.bytes.count ( ), unit.display );

			if ( !unit.key )
				media::mov_not_key ( made );
		}
	}

	media::mov_end ( made );
	delete coder;
	out = media::film ( );
	out.file = made.file;
	media::mov_read ( out );
}

bool proof::hardware_decoding_matches ( ) {
	media::film movie;
	base::list < media::picture > soft;
	bool kept = host::vdec_now.enabled;
	int64_t before = host::vdec_now.decoded;
	bool fine = true;

	avc_test_movie ( 320, 176, 12, movie );
	fine = movie.frames.count ( ) == 12;
	host::vdec_now.enabled = false;
	media::avc_players_now.players.clear ( );

	for ( int32_t i = 0; fine && i < 12; i++ )
		fine = media::film_picture ( movie, ( i * 5 ) % 12, soft.emplace ( ) );

	host::vdec_now.enabled = true;
	media::avc_players_now.players.clear ( );

	for ( int32_t i = 0; fine && i < 12; i++ ) {
		media::picture hard;

		fine = media::film_picture ( movie, ( i * 5 ) % 12, hard ) && hard.rgba.count ( ) == soft [ i ].rgba.count ( ) && base::same ( hard.rgba.data ( ), soft [ i ].rgba.data ( ), hard.rgba.count ( ) );
	}

	bool used = host::vdec_now.decoded > before;
	base::writer said;

	said.add ( "hardware decoding: " ).add ( used ? "used, every frame matches the processor" : "not available here, frames came from the processor" ).add ( "\n" );
	host::print ( said.get ( ) );
	host::vdec_now.enabled = kept;
	media::avc_players_now.players.clear ( );

	return fine;
}

bool proof::h264_reorders_b_frames ( ) {
	media::avc_encoder* coder = new media::avc_encoder ( );
	media::mov_writer made;
	media::picture frame;
	base::list < uint8_t > setup;
	base::list < media::avc_access > units;
	int32_t frames = 11;
	int32_t bidirectional = 0;

	frame.width = 64;
	frame.height = 48;
	frame.rgba.resize ( 64 * 48 * 4 );
	media::avc_encode_open ( *coder, 64, 48, 80, true );
	media::avc_encode_setup ( *coder, setup );
	media::mov_begin ( made, coder->width, coder->height, 25.0, 0, true );
	media::mov_coded ( made, setup.data ( ), setup.count ( ) );

	for ( int32_t step = 0; step <= frames; step++ ) {
		units.clear ( );

		if ( step < frames ) {
			for ( int32_t p = 0; p < 64 * 48; p++ ) {
				int32_t x = p % 64;
				int32_t y = p / 64;
				bool dot = x >= 4 + step * 4 && x < 16 + step * 4 && y >= 16 && y < 32;

				frame.rgba [ p * 4 ] = static_cast < uint8_t > ( dot ? 230 : 30 + x );
				frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( dot ? 220 : 40 + y );
				frame.rgba [ p * 4 + 2 ] = static_cast < uint8_t > ( dot ? 30 : 90 );
				frame.rgba [ p * 4 + 3 ] = 255;
			}

			media::avc_encode_push ( *coder, frame, units );
		} else {
			media::avc_encode_flush ( *coder, units );
		}

		for ( const media::avc_access& unit : units ) {
			media::mov_frame_shown ( made, unit.bytes.data ( ), unit.bytes.count ( ), unit.display );

			if ( !unit.key )
				media::mov_not_key ( made );

			bidirectional += unit.bytes.count ( ) > 4 && ( unit.bytes [ 4 ] & 0x1F ) == 1 && ( unit.bytes [ 4 ] & 0x60 ) == 0 ? 1 : 0;
		}
	}

	media::mov_end ( made );
	delete coder;

	media::film read;
	media::picture back;
	bool placed = true;

	read.file = made.file;

	bool parsed = media::mov_read ( read ) && read.frames.count ( ) == frames;

	for ( int32_t step = 0; parsed && step < frames; step++ ) {
		placed = placed && media::film_picture ( read, step, back ) && back.width == 64;

		int32_t inside = placed ? back.rgba [ ( 24 * 64 + 9 + step * 4 ) * 4 + 1 ] : 0;
		int32_t outside = placed ? back.rgba [ ( 24 * 64 + 21 + step * 4 ) * 4 + 1 ] : 255;

		placed = placed && inside > 180 && ( step * 4 + 21 >= 64 || outside < 120 );
	}

	base::writer said;

	said.add ( "h264 reordered: " ).number ( bidirectional ).add ( " B frames, " ).add ( placed ? "every frame in place" : "frames out of place" ).add ( "\n" );
	host::print ( said.get ( ) );

	return parsed && placed && bidirectional >= 4;
}

bool proof::avc_matches ( const base::list < uint8_t >& setup, const base::list < uint8_t >& sample, const media::avc_encoder& coder ) {
	media::avc_decoder* decoder = new media::avc_decoder ( );
	bool fine = media::avc_setup ( *decoder, setup.data ( ), setup.count ( ) ) && media::avc_sample ( *decoder, sample.data ( ), sample.count ( ) );
	const media::avc_decoder& machine = coder.machine [ 0 ];
	int32_t newest = -1;

	media::avc_flush ( *decoder );
	fine = fine && decoder->ready.count ( ) == 1;

	for ( int32_t i = 0; i < machine.store.count ( ); i++ )
		if ( machine.store [ i ].used && ( newest < 0 || machine.store [ i ].serial > machine.store [ newest ].serial ) )
			newest = i;

	if ( fine && newest >= 0 ) {
		const media::avc_frame& frame = decoder->store [ decoder->ready [ 0 ] ];
		const media::avc_frame& shown = machine.store [ newest ];

		for ( int32_t c = 0; c < 3 && fine; c++ ) {
			fine = frame.planes [ c ].count ( ) == shown.planes [ c ].count ( );

			for ( int32_t i = 0; fine && i < frame.planes [ c ].count ( ); i++ )
				fine = frame.planes [ c ] [ i ] == shown.planes [ c ] [ i ];
		}
	}

	delete decoder;

	return fine && newest >= 0;
}

bool proof::avc_picture_of ( const base::list < uint8_t >& setup, const base::list < uint8_t >& sample, media::picture& out ) {
	media::avc_decoder* decoder = new media::avc_decoder ( );
	bool fine = media::avc_setup ( *decoder, setup.data ( ), setup.count ( ) );

	if ( fine ) {
		media::avc_sample ( *decoder, sample.data ( ), sample.count ( ) );
		media::avc_flush ( *decoder );
		fine = !decoder->ready.empty ( );

		if ( fine )
			media::avc_convert ( *decoder, decoder->ready [ 0 ], out );
	}

	delete decoder;

	return fine;
}

bool proof::mkv_round_trips ( ) {
	media::mkv_writer made;
	media::mkv_writer coded;
	media::avc_encoder coder;
	media::film read;
	media::picture frame;
	media::picture back;
	base::list < uint8_t > packed;
	base::list < uint8_t > setup;
	base::list < float > tone;
	bool wrote = true;

	media::mkv_begin ( made, 48, 32, 12.5, 8000, nullptr, 0 );
	media::avc_encode_begin ( coder, 48, 32, 90 );
	media::avc_encode_setup ( coder, setup );
	media::mkv_begin ( coded, 48, 32, 25.0, 0, setup.data ( ), setup.count ( ) );
	tone.resize ( 640 * 2 );

	for ( int32_t i = 0; i < 5; i++ ) {
		jpeg_scene ( frame, 48, 32 );

		for ( int32_t p = 0; p < 48 * 32; p++ )
			frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( i * 50 );

		wrote = wrote && media::jpeg_write ( frame, media::jpeg_choice { }, packed );
		media::mkv_frame ( made, packed.data ( ), packed.count ( ) );

		for ( int32_t s = 0; s < 640; s++ ) {
			tone [ s * 2 ] = static_cast < float > ( i ) * 0.125f;
			tone [ s * 2 + 1 ] = -0.25f;
		}

		media::mkv_sound ( made, tone.data ( ), 640 );
		media::avc_encode_frame ( coder, frame, packed );
		media::mkv_frame ( coded, packed.data ( ), packed.count ( ) );
	}

	media::mkv_end ( made );
	media::mkv_end ( coded );
	read.file = made.file;

	bool parsed = wrote && made.open.empty ( ) && media::mkv_is ( read.file.data ( ), read.file.count ( ) ) && !media::mov_is ( read.file.data ( ), read.file.count ( ) ) && media::mkv_read ( read ) && read.width == 48 && read.height == 32 && read.frames.count ( ) == 5 && read.rate == 12.5 && read.setup.empty ( );
	bool seen = parsed && media::film_picture ( read, 3, back ) && back.width == 48 && base::absolute ( static_cast < float > ( back.rgba [ ( 16 * 48 + 24 ) * 4 + 1 ] ) - 150.0f ) < 8.0f;
	bool heard = parsed && read.audio.rate == 8000 && read.audio.channels == 2 && read.audio.samples.count ( ) == 6400 && base::absolute ( read.audio.samples [ 2 * 1280 + 100 ] - 0.25f ) < 0.001f && base::absolute ( read.audio.samples [ 2 * 1280 + 101 ] + 0.25f ) < 0.001f;

	read.file = coded.file;

	bool deep = media::mkv_read ( read ) && read.frames.count ( ) == 5 && read.rate == 25.0 && !read.setup.empty ( ) && read.audio.samples.empty ( ) && media::film_picture ( read, 4, back ) && back.width == 48 && back.height == 32 && base::absolute ( static_cast < float > ( back.rgba [ ( 16 * 48 + 24 ) * 4 + 1 ] ) - 200.0f ) < 10.0f;

	read.file.resize ( 40 );

	return parsed && seen && heard && deep && !media::mkv_read ( read );
}

bool proof::flac_round_trips_exactly ( ) {
	media::sound made;
	media::sound back;
	media::sound solo;
	base::list < uint8_t > file;
	base::list < uint8_t > cut;
	uint32_t seed = 7;
	bool exact = true;

	made.rate = 44100;
	made.channels = 2;
	made.samples.resize ( 10000 * 2 );

	for ( int32_t i = 0; i < 10000; i++ ) {
		float tone = base::sine ( static_cast < float > ( i ) * 0.05f ) * 0.5f + base::sine ( static_cast < float > ( i ) * 0.31f ) * 0.2f;

		seed = seed * 1664525u + 1013904223u;

		float hiss = ( static_cast < float > ( seed >> 16 & 255 ) - 128.0f ) / 6000.0f;
		bool quiet = i >= 4096 && i < 8192;

		made.samples [ i * 2 ] = quiet ? 0.0f : base::round ( tone * 32767.0f ) / 32767.0f;
		made.samples [ i * 2 + 1 ] = quiet ? 0.0f : base::round ( ( tone * 0.8f + hiss ) * 32767.0f ) / 32767.0f;
	}

	bool wrote = media::flac_write ( made, 16, file ) && media::flac_is ( file.data ( ), file.count ( ) ) && file.count ( ) < 10000 * 4 * 7 / 10;
	bool read = wrote && media::flac_read ( file.data ( ), file.count ( ), back ) && back.rate == 44100 && back.channels == 2 && back.samples.count ( ) == made.samples.count ( );

	for ( int32_t i = 0; read && exact && i < made.samples.count ( ); i++ )
		exact = base::round ( back.samples [ i ] * 32768.0f ) == base::round ( made.samples [ i ] * 32767.0f );

	cut = file;
	cut.resize ( file.count ( ) - 10 );

	bool partial = read && media::flac_read ( cut.data ( ), cut.count ( ), back ) && back.samples.count ( ) == 4096 * 2 * 2;

	cut [ cut.count ( ) / 4 ] ^= 0x10;

	bool caught = partial && !media::flac_read ( cut.data ( ), cut.count ( ), back );

	solo.rate = 48000;
	solo.channels = 1;
	solo.samples.resize ( 5001 );

	for ( int32_t i = 0; i < 5001; i++ )
		solo.samples [ i ] = base::round ( base::sine ( static_cast < float > ( i ) * 0.02f ) * 0.9f * 8388607.0f ) / 8388607.0f;

	bool deep = media::flac_write ( solo, 24, file ) && media::flac_read ( file.data ( ), file.count ( ), back ) && back.channels == 1 && back.rate == 48000 && back.samples.count ( ) == 5001 && file.count ( ) < 5001 * 3;

	for ( int32_t i = 0; deep && i < 5001; i++ )
		deep = base::round ( back.samples [ i ] * 8388608.0f ) == base::round ( solo.samples [ i ] * 8388607.0f );

	cut.resize ( 64 );

	for ( int32_t i = 0; i < 64; i++ )
		cut [ i ] = static_cast < uint8_t > ( i * 7 );

	return wrote && read && exact && partial && caught && deep && !media::flac_read ( cut.data ( ), cut.count ( ), back ) && !media::flac_write ( solo, 20, file );
}

bool proof::gif_reads_back_its_frames ( ) {
	media::gif_writer made;
	media::film read;
	media::picture frame;
	base::list < uint32_t > pixels;

	pixels.resize ( 64 * 48 );
	media::gif_begin ( made, 64, 48 );

	for ( int32_t step = 0; step < 3; step++ ) {
		for ( int32_t i = 0; i < 64 * 48; i++ )
			pixels [ i ] = 0xFF000000u | static_cast < uint32_t > ( ( i % 64 ) / 8 * 32 ) << 16 | static_cast < uint32_t > ( ( i / 64 ) / 8 * 40 ) << 8 | 0x40u;

		for ( int32_t y = 10; y < 20; y++ )
			for ( int32_t x = 10 + step * 15; x < 20 + step * 15; x++ )
				pixels [ y * 64 + x ] = 0xFFE6C34Au;

		media::gif_frame ( made, pixels.data ( ), 5 );
	}

	media::gif_end ( made );

	bool parsed = media::gif_is ( made.file.data ( ), made.file.count ( ) ) && media::gif_read ( made.file.data ( ), made.file.count ( ), read ) && read.width == 64 && read.height == 48 && read.frames.count ( ) == 3 && read.rate == 20.0;
	bool first = parsed && media::film_picture ( read, 0, frame ) && frame.rgba [ ( 15 * 64 + 15 ) * 4 ] == 0xE6 && frame.rgba [ ( 15 * 64 + 15 ) * 4 + 2 ] == 0x4A && frame.rgba [ ( 15 * 64 + 45 ) * 4 ] != 0xE6 && frame.rgba [ ( 40 * 64 + 60 ) * 4 ] == 224 && frame.rgba [ ( 40 * 64 + 60 ) * 4 + 1 ] == 200 && frame.rgba [ ( 40 * 64 + 60 ) * 4 + 3 ] == 255;
	bool last = parsed && media::film_picture ( read, 2, frame ) && frame.rgba [ ( 15 * 64 + 45 ) * 4 ] == 0xE6 && frame.rgba [ ( 15 * 64 + 15 ) * 4 ] != 0xE6;

	made.file.resize ( made.file.count ( ) / 2 );

	bool cut = media::gif_read ( made.file.data ( ), made.file.count ( ), read ) && read.frames.count ( ) >= 1 && read.frames.count ( ) < 3;

	made.file [ 0 ] = 'X';

	return first && last && cut && !media::gif_read ( made.file.data ( ), made.file.count ( ), read );
}

bool proof::tiff_reads_its_packings ( ) {
	media::picture made;
	media::picture read;
	base::list < uint8_t > file;
	base::list < uint8_t > packed;
	base::list < uint8_t > back;
	const uint8_t runs [ 9 ] = { 0xFE, 0xAA, 0x02, 0x80, 0x00, 0x2A, 0xFD, 0xAA, 0x80 };
	const uint8_t codes [ 6 ] = { 0x80, 0x01, 0xE0, 0x40, 0x80, 0x44 };

	jpeg_scene ( made, 23, 11 );

	for ( int32_t i = 0; i < 23 * 11; i++ )
		made.rgba [ i * 4 + 3 ] = static_cast < uint8_t > ( i * 3 );

	bool plain = media::tiff_write ( made, file ) && media::tiff_is ( file.data ( ), file.count ( ) ) && media::tiff_read ( file.data ( ), file.count ( ), read ) && read.width == 23 && read.height == 11 && base::same ( read.rgba.data ( ), made.rgba.data ( ), 23 * 11 * 4 );
	bool bits = media::tiff_unpack_bits ( runs, 9, back, 64 ) && back.count ( ) == 10 && back [ 0 ] == 0xAA && back [ 2 ] == 0xAA && back [ 3 ] == 0x80 && back [ 5 ] == 0x2A && back [ 9 ] == 0xAA;

	back.clear ( );

	bool words = media::tiff_unpack_lzw ( codes, 6, back, 64 ) && back.count ( ) == 5 && back [ 0 ] == 7 && back [ 1 ] == 7 && back [ 2 ] == 7 && back [ 3 ] == 8 && back [ 4 ] == 8;
	int32_t folder = file [ 4 ] | file [ 5 ] << 8 | file [ 6 ] << 16;

	media::zlib_pack ( file.data ( ) + 8, 23 * 11 * 4, packed );

	base::list < uint8_t > squeezed;

	for ( int32_t i = 0; i < 8; i++ )
		squeezed.push ( file [ i ] );

	for ( uint8_t byte : packed )
		squeezed.push ( byte );

	if ( squeezed.count ( ) & 1 )
		squeezed.push ( 0 );

	int32_t moved = squeezed.count ( );

	for ( int32_t i = folder; i < file.count ( ); i++ )
		squeezed.push ( file [ i ] );

	for ( int32_t i = 0; i < 4; i++ )
		squeezed [ 4 + i ] = static_cast < uint8_t > ( moved >> ( i * 8 ) );

	for ( int32_t i = 0; i < 11; i++ ) {
		uint8_t* entry = squeezed.data ( ) + moved + 2 + i * 12;
		int32_t tag = entry [ 0 ] | entry [ 1 ] << 8;
		int32_t value = tag == 259 ? 8 : tag == 279 ? packed.count ( ) : tag == 258 ? moved + 2 + 11 * 12 + 4 : -1;

		for ( int32_t k = 0; value >= 0 && k < 4; k++ )
			entry [ 8 + k ] = static_cast < uint8_t > ( value >> ( k * 8 ) );
	}

	bool deflated = media::tiff_read ( squeezed.data ( ), squeezed.count ( ), read ) && base::same ( read.rgba.data ( ), made.rgba.data ( ), 23 * 11 * 4 );

	file [ 2 ] = 43;

	return plain && bits && words && deflated && !media::tiff_read ( file.data ( ), file.count ( ), read ) && !media::tiff_read ( squeezed.data ( ), 40, read );
}

bool proof::exr_keeps_bright_values ( ) {
	base::list < float > made;
	base::list < float > read;
	base::list < uint8_t > file;
	base::list < uint8_t > mixed;
	base::list < uint8_t > back;
	const uint8_t runs [ 5 ] = { 0xFE, 0x11, 0x22, 0x02, 0x33 };
	const uint8_t odd [ 7 ] = { 9, 200, 3, 77, 255, 0, 31 };
	int32_t width = 0;
	int32_t height = 0;
	uint32_t seed = 99;

	made.resize ( 37 * 21 * 4 );

	for ( int32_t i = 0; i < 37 * 21 * 4; i++ ) {
		seed = seed * 1664525u + 1013904223u;
		made [ i ] = ( i & 3 ) == 3 ? static_cast < float > ( ( seed >> 8 ) & 255 ) / 255.0f : static_cast < float > ( ( seed >> 8 ) & 4095 ) / 512.0f - 1.0f;
	}

	made [ 4 ] = 6.75f;

	bool halves = media::exr_float_to_half ( 1.0f ) == 0x3C00 && media::exr_float_to_half ( -2.0f ) == 0xC000 && media::exr_float_to_half ( 65504.0f ) == 0x7BFF && media::exr_float_to_half ( 1.0e10f ) == 0x7C00 && media::exr_half_to_float ( 0x3800 ) == 0.5f && media::exr_half_to_float ( 0x0200 ) * 32768.0f == 1.0f && media::exr_float_to_half ( media::exr_half_to_float ( 0x0003 ) ) == 0x0003;
	bool full = media::exr_write ( made.data ( ), 37, 21, true, file ) && media::exr_is ( file.data ( ), file.count ( ) ) && media::exr_read ( file.data ( ), file.count ( ), width, height, read ) && width == 37 && height == 21 && base::same ( read.data ( ), made.data ( ), 37 * 21 * 16 );
	bool cut = !media::exr_read ( file.data ( ), file.count ( ) - 9, width, height, read ) && !media::exr_read ( file.data ( ), 200, width, height, read );
	bool half = media::exr_write ( made.data ( ), 37, 21, false, file ) && media::exr_read ( file.data ( ), file.count ( ), width, height, read ) && read.count ( ) == made.count ( ) && read [ 4 ] == 6.75f;

	for ( int32_t i = 0; half && i < made.count ( ); i++ )
		half = base::absolute ( read [ i ] - made [ i ] ) <= 0.004f;

	bool spans = media::exr_unpack_runs ( runs, 5, back, 5 ) && back [ 0 ] == 0x11 && back [ 1 ] == 0x22 && back [ 2 ] == 0x33 && back [ 4 ] == 0x33;

	media::exr_filter ( odd, 7, mixed );
	media::exr_unfilter ( mixed.data ( ), 7, back );

	const uint8_t coded [ 25 ] = { 0, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 14, 0, 0, 0, 0, 0, 0, 0, 0x04, 0x20, 0x80, 0x88, 0x1C };
	base::list < uint16_t > words;
	uint16_t first = 0;
	uint16_t second = 0;
	uint16_t grid [ 4 ] = { 10, 4, 0, 0 };

	bool codes = media::exr_piz_symbols ( coded, 25, words, 6 ) && words [ 0 ] == 0 && words [ 1 ] == 1 && words [ 2 ] == 1 && words [ 4 ] == 1 && words [ 5 ] == 0 && !media::exr_piz_symbols ( coded, 25, words, 5 ) && !media::exr_piz_symbols ( coded, 24, words, 6 );

	media::exr_wave_pair ( true, 10, 4, first, second );

	bool waves = first == 12 && second == 8;

	media::exr_wave_pair ( false, 16394, 32772, first, second );
	media::exr_wave_back ( grid, 2, 1, 2, 2, 100 );
	waves = waves && first == 12 && second == 8 && grid [ 0 ] == 12 && grid [ 1 ] == 8 && grid [ 2 ] == 12 && grid [ 3 ] == 8;

	return halves && full && cut && half && spans && codes && waves && back.count ( ) == 7 && base::same ( back.data ( ), odd, 7 ) && mixed [ 0 ] == 9;
}

bool proof::psd_reads_flat_pictures ( ) {
	media::picture made;
	media::picture read;
	base::list < uint8_t > file;
	base::list < uint8_t > runs;
	base::list < uint8_t > gray;

	jpeg_scene ( made, 23, 11 );

	for ( int32_t i = 0; i < 23 * 11; i++ )
		made.rgba [ i * 4 + 3 ] = static_cast < uint8_t > ( i * 5 );

	bool plain = media::psd_write ( made, file ) && media::psd_is ( file.data ( ), file.count ( ) ) && media::psd_read ( file.data ( ), file.count ( ), read ) && read.width == 23 && read.height == 11 && base::same ( read.rgba.data ( ), made.rgba.data ( ), 23 * 11 * 4 );
	bool cut = !media::psd_read ( file.data ( ), file.count ( ) - 3, read );

	for ( int32_t i = 0; i < 40; i++ )
		runs.push ( file [ i ] );

	runs [ 39 ] = 1;

	for ( int32_t i = 0; i < 4 * 11; i++ ) {
		runs.push ( 0 );
		runs.push ( 24 );
	}

	for ( int32_t i = 0; i < 4 * 11; i++ ) {
		runs.push ( 22 );

		for ( int32_t x = 0; x < 23; x++ )
			runs.push ( file [ 40 + i * 23 + x ] );
	}

	bool packed = media::psd_read ( runs.data ( ), runs.count ( ), read ) && base::same ( read.rgba.data ( ), made.rgba.data ( ), 23 * 11 * 4 );

	for ( int32_t i = 0; i < 40; i++ )
		gray.push ( file [ i ] );

	gray [ 13 ] = 1;
	gray [ 23 ] = 16;
	gray [ 25 ] = 1;

	for ( int32_t i = 0; i < 23 * 11; i++ ) {
		gray.push ( static_cast < uint8_t > ( i ) );
		gray.push ( 7 );
	}

	bool deep = media::psd_read ( gray.data ( ), gray.count ( ), read ) && read.rgba [ 40 ] == 10 && read.rgba [ 41 ] == 10 && read.rgba [ 42 ] == 10 && read.rgba [ 43 ] == 255;

	return plain && cut && packed && deep;
}

bool proof::webp_reads_lossless_pictures ( ) {
	media::picture made;
	media::picture read;
	base::list < uint8_t > file;
	media::webp_change green;
	media::webp_change guess;
	base::list < uint32_t > pixels;

	jpeg_scene ( made, 23, 11 );

	for ( int32_t i = 0; i < 23 * 11; i++ )
		made.rgba [ i * 4 + 3 ] = static_cast < uint8_t > ( i * 5 );

	bool plain = media::webp_write ( made, file ) && media::webp_is ( file.data ( ), file.count ( ) ) && media::webp_read ( file.data ( ), file.count ( ), read ) && read.width == 23 && read.height == 11 && base::same ( read.rgba.data ( ), made.rgba.data ( ), 23 * 11 * 4 );
	bool cut = !media::webp_read ( file.data ( ), file.count ( ) / 2, read ) && !media::webp_read ( file.data ( ), 40, read );
	bool sums = media::webp_add ( 0xFF80FF01u, 0x02810203u ) == 0x01010104u && media::webp_average ( 0x10203040u, 0x30405060u ) == 0x20304050u && media::webp_select ( 0x00000010u, 0x00000050u, 0x00000048u ) == 0x00000010u && media::webp_clamp_full ( 0x000000F0u, 0x000000F0u, 0x00000010u ) == 0x000000FFu && media::webp_clamp_half ( 0x00000064u, 0x00000032u ) == 0x0000007Du;

	green.kind = 2;
	green.width = 2;
	pixels.push ( 0xFF100520u );
	pixels.push ( 0x80F0F0F0u );
	media::webp_undo ( green, 1, pixels );

	bool greens = pixels [ 0 ] == 0xFF150525u && pixels [ 1 ] == 0x80E0F0E0u;

	guess.kind = 0;
	guess.bits = 2;
	guess.width = 2;
	guess.data.push ( 0x00000200u );
	pixels.clear ( );
	pixels.push ( 0x00000005u );
	pixels.push ( 0x00000003u );
	pixels.push ( 0x00000001u );
	pixels.push ( 0x00000002u );
	media::webp_undo ( guess, 2, pixels );

	return plain && cut && sums && greens && pixels [ 0 ] == 0xFF000005u && pixels [ 1 ] == 0xFF000008u && pixels [ 2 ] == 0xFF000006u && pixels [ 3 ] == 0xFF00000Au;
}

void proof::prores_dump ( const media::prores_frame& from, const char* name ) {
	base::list < uint8_t > bytes;
	base::writer path;
	const base::list < uint16_t >* planes [ 4 ] = { &from.luma, &from.blue, &from.red, &from.alpha };

	for ( const base::list < uint16_t >* plane : planes ) {
		for ( uint16_t sample : *plane ) {
			bytes.push ( static_cast < uint8_t > ( sample ) );
			bytes.push ( static_cast < uint8_t > ( sample >> 8 ) );
		}
	}

	temp_path ( name, path );
	host::write_file ( path.get ( ), bytes.data ( ), bytes.count ( ) );
}

void proof::prores_probe ( ) {
	base::writer path;
	base::writer out_path;
	media::film probe;
	media::prores_frame planes;
	media::prores_frame back;
	media::mov_writer made;
	base::list < uint8_t > packed;

	temp_path ( "slate_prores_probe.mov", path );

	if ( !host::file_exists ( path.get ( ) ) || !host::read_file ( path.get ( ), probe.file ) || !media::mov_read ( probe ) || !probe.prores )
		return;

	if ( !media::prores_read ( probe.file.data ( ) + probe.frames [ 0 ].at, probe.frames [ 0 ].size, planes ) )
		return;

	prores_dump ( planes, "slate_prores_probe.yuv" );
	media::mov_begin ( made, planes.width, planes.height, probe.rate, 0, false );
	made.prores = planes.alpha_type ? 4 : 3;
	media::prores_write ( planes, made.prores, packed );
	media::mov_frame ( made, packed.data ( ), packed.count ( ) );
	media::mov_end ( made );
	temp_path ( "slate_prores_probe_out.mov", out_path );
	host::write_file ( out_path.get ( ), made.file.data ( ), made.file.count ( ) );

	if ( media::prores_read ( packed.data ( ), packed.count ( ), back ) )
		prores_dump ( back, "slate_prores_probe_back.yuv" );
}

bool proof::prores_round_trips ( ) {
	media::picture made;
	media::picture read;
	media::prores_frame planes;
	media::prores_frame again;
	base::list < uint8_t > file;
	base::list < uint8_t > small;
	base::list < uint8_t > bits;
	base::bits_out into;
	base::bits_in from;
	bool codes = true;

	prores_probe ( );
	into.out = &bits;

	for ( uint32_t value = 0; value < 300; value++ ) {
		media::prores_write_code ( into, media::prores_first_code, value );
		media::prores_write_code ( into, media::prores_dc_codes [ value % 4 ], value * 7 );
		media::prores_write_code ( into, media::prores_run_codes [ value % 16 ], value );
		media::prores_write_code ( into, media::prores_level_codes [ value % 9 ], value * 31 );
	}

	base::bits_align ( into );
	from.data = bits.data ( );
	from.size = bits.count ( );

	for ( uint32_t value = 0; value < 300; value++ ) {
		codes = codes && media::prores_read_code ( from, media::prores_first_code ) == value;
		codes = codes && media::prores_read_code ( from, media::prores_dc_codes [ value % 4 ] ) == value * 7;
		codes = codes && media::prores_read_code ( from, media::prores_run_codes [ value % 16 ] ) == value;
		codes = codes && media::prores_read_code ( from, media::prores_level_codes [ value % 9 ] ) == value * 31;
	}

	jpeg_scene ( made, 70, 38 );

	for ( int32_t i = 0; i < 70 * 38; i++ )
		made.rgba [ i * 4 + 3 ] = static_cast < uint8_t > ( ( i % 70 ) * 3 + ( i / 70 > 20 ? 30 : 0 ) );

	media::prores_from_picture ( made, false, planes );

	bool fine = media::prores_write ( planes, 3, file ) && media::prores_read ( file.data ( ), file.count ( ), again ) && again.width == 70 && again.height == 38 && again.chroma == 2 && again.alpha_type == 0;
	media::prores_picture ( again, read );

	bool close = fine && jpeg_gap ( made, read ) >= 0 && jpeg_gap ( made, read ) <= 400;
	bool smaller = media::prores_write ( planes, 0, small ) && small.count ( ) < file.count ( );

	media::prores_from_picture ( made, true, planes );
	file.clear ( );

	bool full = media::prores_write ( planes, 4, file ) && media::prores_read ( file.data ( ), file.count ( ), again ) && again.chroma == 3 && again.alpha_type == 2 && base::same ( again.alpha.data ( ), planes.alpha.data ( ), 70 * 38 * 2 );

	media::prores_picture ( again, read );

	bool clear = full && read.rgba [ ( 30 * 70 + 50 ) * 4 + 3 ] == made.rgba [ ( 30 * 70 + 50 ) * 4 + 3 ] && jpeg_gap ( made, read ) <= 250;
	media::mov_writer reel;
	media::film movie;
	media::picture shown;

	media::mov_begin ( reel, 70, 38, 25.0, 0, false );
	reel.prores = 4;

	for ( int32_t i = 0; i < 3; i++ )
		media::mov_frame ( reel, file.data ( ), file.count ( ) );

	media::mov_end ( reel );
	movie.file = reel.file;

	bool boxed = media::mov_read ( movie ) && movie.prores && movie.frames.count ( ) == 3 && media::film_picture ( movie, 2, shown ) && shown.width == 70 && jpeg_gap ( made, shown ) <= 250;
	bool refused = !media::prores_read ( file.data ( ), file.count ( ) / 2, again ) && !media::prores_read ( file.data ( ), 20, again );

	file [ 4 ] = 'x';

	return codes && close && smaller && clear && boxed && refused && !media::prores_read ( file.data ( ), file.count ( ), again );
}

void proof::vc3_dump ( const media::vc3_frame& from, const char* name ) {
	base::list < uint8_t > bytes;
	base::writer path;
	bool wide = from.depth > 8;

	for ( const base::list < uint16_t >& plane : from.planes ) {
		for ( uint16_t sample : plane ) {
			bytes.push ( static_cast < uint8_t > ( sample ) );

			if ( wide )
				bytes.push ( static_cast < uint8_t > ( sample >> 8 ) );
		}
	}

	temp_path ( name, path );
	host::write_file ( path.get ( ), bytes.data ( ), bytes.count ( ) );
}

void proof::vc3_probe ( ) {
	base::writer path;
	base::writer out_path;
	media::film probe;
	media::vc3_frame planes;
	media::vc3_frame back;
	media::mov_writer made;
	base::list < uint8_t > packed;

	temp_path ( "slate_vc3_probe.mov", path );

	if ( !host::file_exists ( path.get ( ) ) || !host::read_file ( path.get ( ), probe.file ) || !media::mov_read ( probe ) || !probe.vc3 )
		return;

	if ( !media::vc3_read ( probe.file.data ( ) + probe.frames [ 0 ].at, probe.frames [ 0 ].size, planes ) )
		return;

	vc3_dump ( planes, "slate_vc3_probe.yuv" );

	if ( !media::vc3_write ( planes, packed ) )
		return;

	media::mov_begin ( made, planes.width, planes.height, probe.rate, 0, false );
	made.vc3 = planes.id;
	media::mov_frame ( made, packed.data ( ), packed.count ( ) );
	media::mov_end ( made );
	temp_path ( "slate_vc3_probe_out.mov", out_path );
	host::write_file ( out_path.get ( ), made.file.data ( ), made.file.count ( ) );

	if ( media::vc3_read ( packed.data ( ), packed.count ( ), back ) )
		vc3_dump ( back, "slate_vc3_probe_back.yuv" );
}

bool proof::vc3_round_trips ( ) {
	media::picture made;
	media::picture read;
	media::vc3_frame planes;
	media::vc3_frame again;
	base::list < uint8_t > high;
	base::list < uint8_t > low;
	base::list < uint8_t > deep;
	base::list < uint8_t > full;

	vc3_probe ( );
	jpeg_scene ( made, 70, 38 );
	media::vc3_from_picture ( made, 1272, planes );

	bool written = media::vc3_write ( planes, high ) && high.count ( ) % 4096 == 0 && high.count ( ) >= 8192;
	bool parsed = written && media::vc3_read ( high.data ( ), high.count ( ), again ) && again.width == 70 && again.height == 38 && again.depth == 8 && again.chroma == 422 && !again.rgb;

	media::vc3_picture ( again, read );

	bool close = parsed && jpeg_gap ( made, read ) >= 0 && jpeg_gap ( made, read ) <= 250;

	media::vc3_from_picture ( made, 1274, planes );

	bool smaller = media::vc3_write ( planes, low ) && media::vc3_read ( low.data ( ), low.count ( ), again );

	media::vc3_from_picture ( made, 1271, planes );

	bool ten = media::vc3_write ( planes, deep ) && media::vc3_read ( deep.data ( ), deep.count ( ), again ) && again.depth == 10;

	media::vc3_picture ( again, read );
	ten = ten && jpeg_gap ( made, read ) <= 250;
	media::vc3_from_picture ( made, 1270, planes );

	bool rgb = media::vc3_write ( planes, full ) && media::vc3_read ( full.data ( ), full.count ( ), again ) && again.rgb && again.chroma == 444;

	media::vc3_picture ( again, read );
	rgb = rgb && jpeg_gap ( made, read ) <= 250 && !again.alpha;

	media::picture clear = made;
	base::list < uint8_t > keyed;
	base::list < uint8_t > soft;

	for ( int32_t i = 0; i < 70 * 38; i++ )
		clear.rgba [ i * 4 + 3 ] = static_cast < uint8_t > ( i % 70 < 30 ? 255 : i % 70 < 50 ? ( i % 70 ) * 5 : ( i / 70 ) * 6 );

	media::vc3_from_picture ( clear, 1270, planes );

	bool lossless = planes.alpha && media::vc3_write ( planes, keyed ) && media::vc3_read ( keyed.data ( ), keyed.count ( ), again ) && again.alpha && base::same ( again.planes [ 3 ].data ( ), planes.planes [ 3 ].data ( ), 70 * 38 * 2 );

	media::vc3_from_picture ( made, 1272, planes );
	planes.alpha = true;
	planes.planes [ 3 ].resize ( 70 * 38 );

	for ( int32_t i = 0; i < 70 * 38; i++ )
		planes.planes [ 3 ] [ i ] = static_cast < uint16_t > ( i % 70 < 35 ? 255 : 0 );

	bool shaded = media::vc3_write ( planes, soft ) && media::vc3_read ( soft.data ( ), soft.count ( ), again ) && again.alpha && again.planes [ 3 ] [ 10 * 70 + 10 ] > 245 && again.planes [ 3 ] [ 10 * 70 + 60 ] < 10;

	rgb = rgb && lossless && shaded;

	media::mov_writer reel;
	media::film movie;
	media::picture shown;

	media::mov_begin ( reel, 70, 38, 25.0, 0, false );
	reel.vc3 = 1272;

	for ( int32_t i = 0; i < 2; i++ )
		media::mov_frame ( reel, high.data ( ), high.count ( ) );

	media::mov_end ( reel );
	movie.file = reel.file;

	bool boxed = media::mov_read ( movie ) && movie.vc3 && movie.frames.count ( ) == 2 && media::film_picture ( movie, 1, shown ) && shown.width == 70 && jpeg_gap ( made, shown ) <= 250;
	bool refused = !media::vc3_read ( high.data ( ), 600, again ) && !media::vc3_read ( high.data ( ), high.count ( ) / 3, again );

	high [ 0x2B ] = 0x01;

	return close && smaller && ten && rgb && boxed && refused && !media::vc3_read ( high.data ( ), high.count ( ), again );
}

void proof::avc_encode_probe ( ) {
	base::writer input_path;
	base::writer output_path;
	base::list < uint8_t > input;
	base::list < uint8_t > stream;
	media::avc_encoder* coder = new media::avc_encoder ( );

	temp_path ( "slate_enc_probe.rgba", input_path );
	temp_path ( "slate_avc_probe.264", output_path );

	if ( !host::file_exists ( input_path.get ( ) ) || !host::read_file ( input_path.get ( ), input ) || input.count ( ) < 12 ) {
		delete coder;

		return;
	}

	int32_t width = static_cast < int32_t > ( input [ 0 ] | input [ 1 ] << 8 );
	int32_t height = static_cast < int32_t > ( input [ 2 ] | input [ 3 ] << 8 );
	int32_t quality = input [ 4 ];
	int64_t frame_size = static_cast < int64_t > ( width ) * height * 4;
	media::picture frame;

	media::avc_encode_begin ( *coder, width, height, quality );

	const base::list < uint8_t >* sets [ 2 ] = { &coder->sequence, &coder->set };

	for ( const base::list < uint8_t >* each : sets ) {
		stream.push ( 0 );
		stream.push ( 0 );
		stream.push ( 0 );
		stream.push ( 1 );

		for ( uint8_t byte : *each )
			stream.push ( byte );
	}

	frame.width = width;
	frame.height = height;
	frame.rgba.resize ( static_cast < int32_t > ( frame_size ) );

	for ( int64_t at = 8; frame_size > 0 && at + frame_size <= input.count ( ); at += frame_size ) {
		base::list < uint8_t > sample;

		for ( int64_t i = 0; i < frame_size; i++ )
			frame.rgba [ static_cast < int32_t > ( i ) ] = input [ static_cast < int32_t > ( at + i ) ];

		media::avc_encode_frame ( *coder, frame, sample );

		for ( int32_t i = 0; i + 4 <= sample.count ( ); ) {
			int32_t length = static_cast < int32_t > ( media::mov_number ( sample.data ( ) + i, 4 ) );

			stream.push ( 0 );
			stream.push ( 0 );
			stream.push ( 0 );
			stream.push ( 1 );

			for ( int32_t k = 0; k < length; k++ )
				stream.push ( sample [ i + 4 + k ] );

			i += 4 + length;
		}
	}

	host::write_file ( output_path.get ( ), stream.data ( ), stream.count ( ) );
	delete coder;
}

void proof::avc_access_units ( const base::list < uint8_t >& file, base::list < int32_t >& units ) {
	bool slice_seen = false;

	for ( int32_t i = 0; i + 3 < file.count ( ); i++ ) {
		if ( file [ i ] != 0 || file [ i + 1 ] != 0 || file [ i + 2 ] != 1 )
			continue;

		int32_t type = file [ i + 3 ] & 31;
		bool first_slice = ( type == 1 || type == 2 || type == 5 ) && i + 4 < file.count ( ) && ( file [ i + 4 ] & 128 ) != 0;
		bool opens = type == 9 || type == 7 || type == 8 || type == 6 || first_slice;
		int32_t at = i > 0 && file [ i - 1 ] == 0 ? i - 1 : i;

		if ( units.empty ( ) || ( opens && slice_seen ) ) {
			units.push ( at );
			slice_seen = false;
		}

		if ( type == 1 || type == 2 || type == 5 )
			slice_seen = true;

		i += 2;
	}
}

void proof::avc_probe ( ) {
	base::writer path;
	base::writer out_path;
	media::film probe;
	media::avc_decoder* decoder = new media::avc_decoder ( );
	base::list < uint8_t > bytes;

	temp_path ( "slate_avc_probe.mp4", path );

	base::writer raw_path;
	base::list < int32_t > units;
	bool raw = false;

	temp_path ( "slate_avc_probe.264", raw_path );

	if ( host::file_exists ( raw_path.get ( ) ) && host::read_file ( raw_path.get ( ), probe.file ) ) {
		raw = true;
		decoder->length_bytes = 0;
		avc_access_units ( probe.file, units );
	} else if ( !host::file_exists ( path.get ( ) ) || !host::read_file ( path.get ( ), probe.file ) || !media::mov_read ( probe ) || probe.setup.empty ( ) ) {
		delete decoder;

		return;
	} else {
		media::avc_setup ( *decoder, probe.setup.data ( ), probe.setup.count ( ) );
	}

	int32_t count = raw ? units.count ( ) : probe.frames.count ( );

	for ( int32_t i = 0; i <= count; i++ ) {
		if ( i < count && raw )
			media::avc_sample ( *decoder, probe.file.data ( ) + units [ i ], ( i + 1 < count ? units [ i + 1 ] : probe.file.count ( ) ) - units [ i ] );
		else if ( i < count )
			media::avc_sample ( *decoder, probe.file.data ( ) + probe.frames [ i ].at, probe.frames [ i ].size );
		else
			media::avc_flush ( *decoder );

		for ( int32_t slot : decoder->ready ) {
			const media::avc_frame& frame = decoder->store [ slot ];
			const media::avc_sequence& sequence = *decoder->sequence;
			int32_t unit_x = sequence.chroma == 1 || sequence.chroma == 2 ? 2 : 1;
			int32_t unit_y = ( sequence.chroma == 1 ? 2 : 1 ) * ( sequence.frames_only ? 1 : 2 );
			int32_t sub_x = sequence.chroma == 3 ? 1 : 2;
			int32_t sub_y = sequence.chroma <= 1 ? 2 : 1;
			int32_t width = frame.width - ( sequence.crop [ 0 ] + sequence.crop [ 1 ] ) * unit_x;
			int32_t height = frame.height - ( sequence.crop [ 2 ] + sequence.crop [ 3 ] ) * unit_y;
			bool wide = sequence.depth > 8;

			for ( int32_t c = 0; c < 3; c++ ) {
				int32_t plane_w = c == 0 ? width : width / sub_x;
				int32_t plane_h = c == 0 ? height : height / sub_y;
				int32_t stride = c == 0 ? frame.width : frame.chroma_width;
				int32_t left = c == 0 ? sequence.crop [ 0 ] * unit_x : sequence.crop [ 0 ] * unit_x / sub_x;
				int32_t top = c == 0 ? sequence.crop [ 2 ] * unit_y : sequence.crop [ 2 ] * unit_y / sub_y;

				for ( int32_t y = 0; y < plane_h; y++ ) {
					for ( int32_t x = 0; x < plane_w; x++ ) {
						bool gray = c > 0 && sequence.chroma == 0;
						uint16_t sample = gray ? static_cast < uint16_t > ( 1 << ( sequence.depth - 1 ) ) : frame.planes [ c ] [ ( top + y ) * stride + left + x ];

						bytes.push ( static_cast < uint8_t > ( sample ) );

						if ( wide )
							bytes.push ( static_cast < uint8_t > ( sample >> 8 ) );
					}
				}
			}
		}

		media::avc_release ( *decoder );
	}

	temp_path ( "slate_avc_probe.yuv", out_path );
	host::write_file ( out_path.get ( ), bytes.data ( ), bytes.count ( ) );
	delete decoder;
}

bool proof::avc_decodes_streams ( ) {
	media::picture frame;
	media::avc_encoder coder;
	media::mov_writer reel;
	media::film movie;
	media::picture shown;
	base::list < uint8_t > setup;
	bool close = true;

	avc_encode_probe ( );
	avc_probe ( );
	jpeg_scene ( frame, 48, 32 );
	media::avc_encode_begin ( coder, 48, 32, 80 );
	media::avc_encode_setup ( coder, setup );
	media::mov_begin ( reel, coder.width, coder.height, 25.0, 0, true );
	media::mov_coded ( reel, setup.data ( ), setup.count ( ) );

	for ( int32_t i = 0; i < 4; i++ ) {
		base::list < uint8_t > sample;

		for ( int32_t p = 0; p < 48 * 32; p++ )
			frame.rgba [ p * 4 + 1 ] = static_cast < uint8_t > ( i * 60 );

		media::avc_encode_frame ( coder, frame, sample );
		media::mov_frame ( reel, sample.data ( ), sample.count ( ) );
	}

	media::mov_end ( reel );
	movie.file = reel.file;

	bool parsed = media::mov_read ( movie ) && !movie.setup.empty ( ) && movie.frames.count ( ) == 4;

	for ( int32_t i = 3; parsed && i >= 0; i-- ) {
		bool got = media::film_picture ( movie, i, shown );

		close = close && got && shown.width == 48 && base::absolute ( static_cast < float > ( shown.rgba [ ( 16 * 48 + 24 ) * 4 + 1 ] ) - static_cast < float > ( i * 60 ) ) < 12.0f;
	}

	media::avc_decoder* damaged = new media::avc_decoder ( );
	base::list < uint8_t > broken = movie.file;

	for ( int32_t i = movie.frames [ 1 ].at + 6; i < movie.frames [ 1 ].at + movie.frames [ 1 ].size; i += 3 )
		broken [ i ] = static_cast < uint8_t > ( broken [ i ] ^ 0xA5 );

	media::avc_setup ( *damaged, movie.setup.data ( ), movie.setup.count ( ) );

	for ( int32_t i = 0; i < movie.frames.count ( ); i++ )
		media::avc_sample ( *damaged, broken.data ( ) + movie.frames [ i ].at, movie.frames [ i ].size );

	media::avc_flush ( *damaged );

	bool survived = !damaged->ready.empty ( );

	delete damaged;

	return parsed && close && survived;
}

bool proof::jpeg_turns_and_rejects ( ) {
	media::picture pair;
	media::picture made;
	media::picture read;
	base::list < uint8_t > file;
	base::list < uint8_t > turned;
	const uint8_t note [ 36 ] = { 0xFF, 0xE1, 0, 34, 'E', 'x', 'i', 'f', 0, 0, 'M', 'M', 0, 42, 0, 0, 0, 8, 0, 1, 0x01, 0x12, 0, 3, 0, 0, 0, 1, 0, 6, 0, 0, 0, 0, 0, 0 };

	pair.width = 2;
	pair.height = 1;
	pair.rgba.resize ( 8 );
	pair.rgba [ 0 ] = 10;
	pair.rgba [ 4 ] = 20;

	media::picture right = pair;
	media::picture around = pair;
	media::picture left = pair;

	media::jpeg_turn ( right, 6 );
	media::jpeg_turn ( around, 3 );
	media::jpeg_turn ( left, 8 );

	bool turns = right.width == 1 && right.height == 2 && right.rgba [ 0 ] == 10 && right.rgba [ 4 ] == 20 && around.width == 2 && around.rgba [ 0 ] == 20 && left.height == 2 && left.rgba [ 0 ] == 20 && left.rgba [ 4 ] == 10;

	jpeg_scene ( made, 40, 24 );

	if ( !media::jpeg_write ( made, media::jpeg_choice { }, file ) )
		return false;

	turned.push ( 0xFF );
	turned.push ( 0xD8 );

	for ( uint8_t byte : note )
		turned.push ( byte );

	for ( int32_t i = 2; i < file.count ( ); i++ )
		turned.push ( file [ i ] );

	bool upright = media::jpeg_read ( turned.data ( ), turned.count ( ), read ) && read.width == 24 && read.height == 40;
	bool cut = media::jpeg_read ( file.data ( ), file.count ( ) - file.count ( ) / 3, read ) && read.width == 40 && read.height == 24;
	bool headless = !media::jpeg_read ( file.data ( ), 30, read ) && read.width == 0;

	for ( int32_t i = file.count ( ) - 200; i < file.count ( ) - 2; i += 7 )
		file [ i ] = static_cast < uint8_t > ( file [ i ] ^ 0x5A );

	media::jpeg_read ( file.data ( ), file.count ( ), read );
	file [ 0 ] = 0;

	return turns && upright && cut && headless && !media::jpeg_read ( file.data ( ), file.count ( ), read );
}