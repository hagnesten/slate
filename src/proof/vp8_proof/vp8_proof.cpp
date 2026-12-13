#include "proof/vp8_proof/vp8_proof.h"
#include "proof/webp_samples/webp_samples.h"
#include "media/images/webp/webp.h"
#include "media/images/webp_anim/webp_anim.h"
#include "base/digest/digest.h"
#include "base/math/math.h"
#include "host/files/files.h"
#include "host/environment/environment.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/memory/memory.h"

bool proof::vp8_body ( const uint8_t* data, int64_t size, const uint8_t*& body, int64_t& bytes ) {
	int64_t at = 12;

	while ( at + 8 <= size ) {
		int64_t length = media::webp_chunk_size ( data + at );

		if ( media::webp_named ( data + at, "VP8 " ) ) {
			body = data + at + 8;
			bytes = length;

			return at + 8 + length <= size;
		}

		at += 8 + length + ( length & 1 );
	}

	return false;
}

void proof::vp8_planes ( const media::vp8_picture& from, base::list < uint8_t >& out ) {
	int32_t chroma_w = ( from.width + 1 ) / 2;
	int32_t chroma_h = ( from.height + 1 ) / 2;

	out.clear ( );

	for ( int32_t y = 0; y < from.height; y++ )
		for ( int32_t x = 0; x < from.width; x++ )
			out.push ( from.y [ ( y + 1 ) * from.stride_y + x + 1 ] );

	for ( int32_t plane = 0; plane < 2; plane++ )
		for ( int32_t y = 0; y < chroma_h; y++ )
			for ( int32_t x = 0; x < chroma_w; x++ )
				out.push ( ( plane == 0 ? from.u : from.v ) [ ( y + 1 ) * from.stride_c + x + 1 ] );
}

int32_t proof::vp8_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		if ( !base::ends ( each.name.get ( ), ".webp" ) )
			continue;

		base::writer path;
		base::writer reference;
		base::list < uint8_t > file;
		base::list < uint8_t > expected;
		base::list < uint8_t > planes;
		media::vp8_picture decoded;
		const uint8_t* body = nullptr;
		int64_t bytes = 0;
		int32_t wrong = 0;
		int32_t length = base::length ( each.name.get ( ) );

		path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );
		reference.add ( folder ).letter ( '/' );

		for ( int32_t i = 0; i < length - 5; i++ )
			reference.letter ( each.name.get ( ) [ i ] );

		reference.add ( ".yuv" );

		bool read = host::read_file ( path.get ( ), file ) && host::read_file ( reference.get ( ), expected ) && vp8_body ( file.data ( ), file.count ( ), body, bytes ) && media::vp8_decode ( body, bytes, decoded );

		if ( read ) {
			vp8_planes ( decoded, planes );

			for ( int32_t i = 0; i < planes.count ( ) && i < expected.count ( ); i++ )
				wrong += planes [ i ] != expected [ i ] ? 1 : 0;

			wrong += planes.count ( ) != expected.count ( ) ? 1000000 : 0;
		}

		base::writer said;

		said.add ( each.name.get ( ) ).add ( read ? " decoded, " : " failed, " ).number ( wrong ).add ( " samples differ\n" );
		host::print ( said.get ( ) );
		failed += !read || wrong ? 1 : 0;
	}

	return failed;
}

bool proof::vp8_decodes_like_libwebp ( ) {
	char folder [ 512 ] = { };
	media::vp8_picture decoded;
	media::picture clear;
	base::list < uint8_t > planes;
	base::list < uint8_t > alpha;
	const uint8_t* body = nullptr;
	int64_t bytes = 0;
	uint8_t sum [ 16 ];

	if ( host::environment_read ( "SLATE_VP8_DIR", folder, 512 ) && folder [ 0 ] && vp8_compare_folder ( folder ) != 0 )
		return false;

	bool lossy = vp8_body ( webp_sample_odd, webp_sample_odd_size, body, bytes ) && media::vp8_decode ( body, bytes, decoded ) && decoded.width == 36 && decoded.height == 28;

	if ( lossy ) {
		vp8_planes ( decoded, planes );
		base::md5 ( planes.data ( ), planes.count ( ), sum );
		lossy = base::same ( sum, webp_sample_odd_planes, 16 );
	}

	bool masked = media::webp_read ( webp_sample_alpha, webp_sample_alpha_size, clear ) && clear.width == 96 && clear.height == 64;

	if ( masked ) {
		for ( int32_t i = 0; i < 96 * 64; i++ )
			alpha.push ( clear.rgba [ i * 4 + 3 ] );

		base::md5 ( alpha.data ( ), alpha.count ( ), sum );
		masked = base::same ( sum, webp_sample_alpha_plane, 16 );
	}

	bool refused = !media::vp8_decode ( body, 20, decoded ) && !media::webp_read ( webp_sample_odd, 40, clear );

	return lossy && masked && refused;
}

void proof::webp_put32 ( base::list < uint8_t >& out, uint32_t value ) {
	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

void proof::webp_put24 ( base::list < uint8_t >& out, uint32_t value ) {
	for ( int32_t i = 0; i < 3; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

bool proof::webp_animations_play ( ) {
	base::list < uint8_t > file;
	media::film movie;
	media::picture still;
	media::picture first;
	const uint8_t* chunk = webp_sample_odd + 12;
	int32_t chunk_bytes = webp_sample_odd_size - 12;
	const uint32_t offsets [ 2 ] = { 0, 4 };
	const uint32_t durations [ 2 ] = { 100, 300 };

	file.push ( 'R' );
	file.push ( 'I' );
	file.push ( 'F' );
	file.push ( 'F' );
	webp_put32 ( file, 0 );
	file.push ( 'W' );
	file.push ( 'E' );
	file.push ( 'B' );
	file.push ( 'P' );
	file.push ( 'V' );
	file.push ( 'P' );
	file.push ( '8' );
	file.push ( 'X' );
	webp_put32 ( file, 10 );
	file.push ( 0x02 );
	webp_put24 ( file, 0 );
	webp_put24 ( file, 43 );
	webp_put24 ( file, 35 );
	file.push ( 'A' );
	file.push ( 'N' );
	file.push ( 'I' );
	file.push ( 'M' );
	webp_put32 ( file, 6 );
	webp_put32 ( file, 0 );
	file.push ( 0 );
	file.push ( 0 );

	for ( int32_t f = 0; f < 2; f++ ) {
		file.push ( 'A' );
		file.push ( 'N' );
		file.push ( 'M' );
		file.push ( 'F' );
		webp_put32 ( file, static_cast < uint32_t > ( 16 + chunk_bytes ) );
		webp_put24 ( file, offsets [ f ] );
		webp_put24 ( file, offsets [ f ] );
		webp_put24 ( file, 35 );
		webp_put24 ( file, 27 );
		webp_put24 ( file, durations [ f ] );
		file.push ( f == 0 ? 0x01 : 0x00 );

		for ( int32_t i = 0; i < chunk_bytes; i++ )
			file.push ( chunk [ i ] );
	}

	uint32_t whole = static_cast < uint32_t > ( file.count ( ) - 8 );

	for ( int32_t i = 0; i < 4; i++ )
		file [ 4 + i ] = static_cast < uint8_t > ( whole >> ( i * 8 ) );

	bool read = media::webp_animated ( file.data ( ), file.count ( ) ) && media::webp_movie_read ( file.data ( ), file.count ( ), movie ) && movie.width == 44 && movie.height == 36 && movie.frames.count ( ) == 2 && base::absolute ( static_cast < float > ( movie.rate - 5.0 ) ) < 0.001f;
	bool placed = read && media::webp_read ( webp_sample_odd, webp_sample_odd_size, still ) && media::film_picture ( movie, 0, first );

	for ( int32_t y = 0; placed && y < 28; y++ )
		for ( int32_t x = 0; placed && x < 36; x++ )
			for ( int32_t c = 0; placed && c < 3; c++ )
				placed = first.rgba [ ( y * 44 + x ) * 4 + c ] == still.rgba [ ( y * 36 + x ) * 4 + c ];

	bool empty = placed && first.rgba [ ( 35 * 44 + 43 ) * 4 + 3 ] == 0;
	bool moved = read && media::film_picture ( movie, 1, first ) && first.rgba [ ( 2 * 44 + 2 ) * 4 + 3 ] == 0 && first.rgba [ ( 10 * 44 + 10 ) * 4 ] == still.rgba [ ( 2 * 36 + 2 ) * 4 ];

	return read && placed && empty && moved && !media::webp_animated ( webp_sample_odd, webp_sample_odd_size );
}