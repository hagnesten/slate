#include "proof/vp8_proof/vp8_proof.h"
#include "proof/webp_samples/webp_samples.h"
#include "proof/vp8_samples/vp8_samples.h"
#include "media/images/webp/webp.h"
#include "media/images/webp_anim/webp_anim.h"
#include "media/video/mkv/mkv.h"
#include "media/video/vp8_encode/vp8_encode.h"
#include "proof/matte_proof/matte_proof.h"
#include "comp/project/project.h"
#include "actions/script/script.h"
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

int32_t proof::vp8_compare_stream ( const base::list < uint8_t >& file, const base::list < uint8_t >& expected, int32_t& frames, int32_t& first_bad ) {
	media::vp8_decoder* decoder = new ( base::allocate ( sizeof ( media::vp8_decoder ) ) ) media::vp8_decoder ( );
	base::list < uint8_t > planes;
	int32_t wrong = 0;
	int64_t at = 32;
	int64_t used = 0;

	frames = 0;
	first_bad = -1;

	while ( file.count ( ) >= 32 && at + 12 <= file.count ( ) ) {
		int64_t size = file [ at ] | file [ at + 1 ] << 8 | file [ at + 2 ] << 16 | static_cast < int64_t > ( file [ at + 3 ] ) << 24;

		at += 12;

		if ( at + size > file.count ( ) )
			break;

		bool decoded = media::vp8_frame ( *decoder, file.data ( ) + at, size );

		at += size;

		if ( !decoded ) {
			wrong += 1000000;

			break;
		}

		if ( !decoder->show )
			continue;

		vp8_planes ( decoder->picture, planes );

		int32_t here = 0;

		for ( int32_t i = 0; i < planes.count ( ); i++ )
			here += used + i < expected.count ( ) && planes [ i ] == expected [ used + i ] ? 0 : 1;

		if ( here && first_bad < 0 )
			first_bad = frames;

		wrong += here;
		used += planes.count ( );
		frames++;
	}

	wrong += used != expected.count ( ) ? 1000000 : 0;
	decoder->~vp8_decoder ( );
	base::release ( decoder );

	return wrong;
}

int32_t proof::vp8_compare_folder ( const char* folder ) {
	base::list < host::folder_entry > entries;
	int32_t failed = 0;

	if ( !host::list_folder ( folder, entries ) )
		return 1;

	for ( const host::folder_entry& each : entries ) {
		if ( base::ends ( each.name.get ( ), ".webm" ) ) {
			base::writer path;
			base::writer reference;
			base::list < uint8_t > ivf;
			base::list < uint8_t > expected;
			media::film movie;
			int32_t length = base::length ( each.name.get ( ) );
			int32_t frames = 0;
			int32_t first_bad = -1;

			path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );
			reference.add ( folder ).letter ( '/' );

			for ( int32_t i = 0; i < length - 5; i++ )
				reference.letter ( each.name.get ( ) [ i ] );

			reference.add ( ".yuv" );

			bool read = host::read_file ( path.get ( ), movie.file ) && host::read_file ( reference.get ( ), expected ) && media::mkv_read ( movie ) && movie.vp8;
			int32_t wrong = 1;

			if ( read ) {
				for ( int32_t i = 0; i < 32; i++ )
					ivf.push ( 0 );

				for ( const media::film_frame& frame : movie.packets.empty ( ) ? movie.frames : movie.packets ) {
					for ( int32_t i = 0; i < 4; i++ )
						ivf.push ( static_cast < uint8_t > ( frame.size >> ( i * 8 ) ) );

					for ( int32_t i = 0; i < 8; i++ )
						ivf.push ( 0 );

					for ( int32_t i = 0; i < frame.size; i++ )
						ivf.push ( movie.file [ frame.at + i ] );
				}

				wrong = vp8_compare_stream ( ivf, expected, frames, first_bad );

				media::picture late;
				media::picture early;
				media::picture again;
				bool seeks = movie.frames.count ( ) == frames && media::film_picture ( movie, frames - 1, late ) && media::film_picture ( movie, 3, early ) && media::film_picture ( movie, frames - 1, again ) && late.width == movie.width && late.rgba.count ( ) == again.rgba.count ( );

				for ( int32_t i = 0; seeks && i < late.rgba.count ( ); i++ )
					seeks = late.rgba [ i ] == again.rgba [ i ];

				wrong += seeks ? 0 : 1;
			}

			base::writer said;

			said.add ( each.name.get ( ) ).add ( " " ).number ( frames ).add ( " frames, " ).number ( wrong ).add ( " samples differ, first at frame " ).number ( first_bad ).add ( "\n" );
			host::print ( said.get ( ) );
			failed += wrong ? 1 : 0;

			continue;
		}

		if ( base::ends ( each.name.get ( ), ".ivf" ) ) {
			base::writer path;
			base::writer reference;
			base::list < uint8_t > file;
			base::list < uint8_t > expected;
			int32_t length = base::length ( each.name.get ( ) );
			int32_t frames = 0;
			int32_t first_bad = -1;

			path.add ( folder ).letter ( '/' ).add ( each.name.get ( ) );
			reference.add ( folder ).letter ( '/' );

			for ( int32_t i = 0; i < length - 4; i++ )
				reference.letter ( each.name.get ( ) [ i ] );

			reference.add ( ".yuv" );

			bool read = host::read_file ( path.get ( ), file ) && host::read_file ( reference.get ( ), expected );
			int32_t wrong = read ? vp8_compare_stream ( file, expected, frames, first_bad ) : 1;
			base::writer said;

			said.add ( each.name.get ( ) ).add ( " " ).number ( frames ).add ( " frames, " ).number ( wrong ).add ( " samples differ, first at frame " ).number ( first_bad ).add ( "\n" );
			host::print ( said.get ( ) );
			failed += wrong ? 1 : 0;

			continue;
		}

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

bool proof::vp8_inter_frames_decode ( ) {
	media::vp8_decoder* decoder = new ( base::allocate ( sizeof ( media::vp8_decoder ) ) ) media::vp8_decoder ( );
	base::list < uint8_t > all;
	base::list < uint8_t > planes;
	int64_t at = 32;
	int32_t shown = 0;
	int32_t hidden = 0;
	int32_t inter = 0;
	bool fine = true;
	uint8_t sum [ 16 ];

	while ( fine && at + 12 <= vp8_sample_stream_size ) {
		int64_t size = vp8_sample_stream [ at ] | vp8_sample_stream [ at + 1 ] << 8 | vp8_sample_stream [ at + 2 ] << 16;

		at += 12;
		fine = at + size <= vp8_sample_stream_size && media::vp8_frame ( *decoder, vp8_sample_stream + at, size );
		at += size;

		if ( !fine )
			break;

		inter += decoder->key ? 0 : 1;

		if ( !decoder->show ) {
			hidden++;

			continue;
		}

		vp8_planes ( decoder->picture, planes );

		for ( uint8_t each : planes )
			all.push ( each );

		shown++;
	}

	bool refused = !media::vp8_frame ( *decoder, vp8_sample_stream + 32 + 12, 2 );

	decoder->~vp8_decoder ( );
	base::release ( decoder );
	base::md5 ( all.data ( ), all.count ( ), sum );

	media::vp8_decoder* fresh = new ( base::allocate ( sizeof ( media::vp8_decoder ) ) ) media::vp8_decoder ( );
	int64_t second = 32 + 12 + ( vp8_sample_stream [ 32 ] | vp8_sample_stream [ 33 ] << 8 | vp8_sample_stream [ 34 ] << 16 );
	int64_t second_size = vp8_sample_stream [ second ] | vp8_sample_stream [ second + 1 ] << 8 | vp8_sample_stream [ second + 2 ] << 16;
	bool needs_key = ( vp8_sample_stream [ second + 12 ] & 1 ) && !media::vp8_frame ( *fresh, vp8_sample_stream + second + 12, second_size );

	fresh->~vp8_decoder ( );
	base::release ( fresh );

	return fine && shown == vp8_sample_stream_frames && hidden > 0 && inter > 0 && base::same ( sum, vp8_sample_stream_planes, 16 ) && refused && needs_key;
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

double proof::vp8_round_trip ( int32_t width, int32_t height, int32_t quality ) {
	media::picture source;
	media::vp8_picture decoded;
	base::list < uint8_t > coded;
	base::list < uint8_t > back;
	int32_t reach = base::least ( width, height ) / 3;
	double error = 0.0;

	source.width = width;
	source.height = height;
	source.rgba.resize ( width * height * 4 );

	for ( int32_t y = 0; y < height; y++ ) {
		for ( int32_t x = 0; x < width; x++ ) {
			uint8_t* pixel = source.rgba.data ( ) + ( y * width + x ) * 4;
			bool inside = ( x - width / 2 ) * ( x - width / 2 ) + ( y - height / 2 ) * ( y - height / 2 ) < reach * reach;

			pixel [ 0 ] = static_cast < uint8_t > ( x * 255 / base::most ( width - 1, 1 ) );
			pixel [ 1 ] = static_cast < uint8_t > ( y * 255 / base::most ( height - 1, 1 ) );
			pixel [ 2 ] = static_cast < uint8_t > ( inside ? 220 : 60 );
			pixel [ 3 ] = 255;
		}
	}

	if ( !media::vp8_encode ( source, quality, coded ) || !media::vp8_decode ( coded.data ( ), coded.count ( ), decoded ) || decoded.width != width || decoded.height != height )
		return 0.0;

	back.resize ( width * height * 4 );
	media::vp8_to_rgba ( decoded, back.data ( ) );

	for ( int32_t i = 0; i < width * height; i++ ) {
		for ( int32_t c = 0; c < 3; c++ ) {
			double gap = static_cast < double > ( source.rgba [ i * 4 + c ] ) - static_cast < double > ( back [ i * 4 + c ] );

			error += gap * gap;
		}
	}

	double mean = error / static_cast < double > ( width * height * 3 );

	return mean <= 0.0 ? 99.0 : 10.0 * static_cast < double > ( base::logarithm ( static_cast < float > ( 65025.0 / mean ) ) ) / 2.302585;
}

bool proof::webm_renders_with_vp8 ( ) {
	double sharp = vp8_round_trip ( 96, 64, 90 );
	double odd = vp8_round_trip ( 70, 45, 90 );
	double tiny = vp8_round_trip ( 1, 1, 90 );
	double rough = vp8_round_trip ( 96, 64, 20 );
	base::writer path;
	base::writer script;
	base::writer out;
	media::picture frame;

	temp_path ( "slate_proof_render.webm", path );
	comp::project_reset ( );
	script.add ( "comp_create name=Web width=160 height=96 duration=0.4 rate=10\nlayer_add_solid name=Back color=#203040 width=160 height=96\nlayer_add_shape name=Dot shape=ellipse width=40 color=#e6c34a\nrender_add path=\"" ).add ( path.get ( ) ).add ( "\"\nrender_start\nfootage_import path=\"" ).add ( path.get ( ) ).add ( "\"" );

	bool rendered = actions::script_run ( script.get ( ), out ) == 0;
	const comp::footage* made = comp::project_find_footage ( "slate_proof_render.webm" );
	bool read = rendered && made && made->film.frames.count ( ) == 4 && media::film_picture ( made->film, 2, frame ) && frame.width == 160 && frame.height == 96;
	bool centered = read && frame.rgba [ ( 48 * 160 + 80 ) * 4 ] > 180 && frame.rgba [ ( 48 * 160 + 80 ) * 4 + 2 ] < 120 && frame.rgba [ ( 8 * 160 + 8 ) * 4 + 2 ] > 40 && frame.rgba [ ( 8 * 160 + 8 ) * 4 ] < 60;
	int32_t refused = actions::script_run ( "render_add path=x.webm codec=h264\nrender_add path=x.mkv codec=vp8", out );

	comp::project_reset ( );
	host::remove_file ( path.get ( ) );

	return sharp > 30.0 && odd > 28.0 && tiny > 32.0 && rough > 18.0 && rough < sharp && read && centered && refused == 2;
}