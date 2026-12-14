#include "comp/footage/footage.h"
#include "comp/project/project.h"
#include "comp/proxy/proxy.h"
#include "media/video/mxf/mxf.h"
#include "media/video/ivf/ivf.h"
#include "media/images/psd_layers/psd_layers.h"
#include "media/images/webp_anim/webp_anim.h"
#include "media/images/png/png.h"
#include "media/images/jpeg/jpeg.h"
#include "media/sound/wav/wav.h"
#include "media/sound/flac/flac.h"
#include "media/sound/mp3/mp3.h"
#include "media/sound/aac/aac.h"
#include "media/sound/ogg/ogg.h"
#include "media/images/gif_read/gif_read.h"
#include "media/images/tiff/tiff.h"
#include "media/images/exr/exr.h"
#include "media/images/psd/psd.h"
#include "media/images/webp/webp.h"
#include "media/video/avc/avc_decode/avc_decode.h"
#include "draw/svg/svg.h"
#include "draw/working/working.h"
#include "media/color/spaces/spaces.h"
#include "base/matrix/matrix.h"
#include "host/files/files.h"
#include "host/threads/threads.h"
#include "plugins/plugin_import/plugin_import.h"
#include "plugins/plugin_movies/plugin_movies.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

base::list < comp::footage_shown > comp::footage_cache_now;

int32_t comp::footage_cache_next = 0;

comp::footage_scratch comp::footage_scratch_now;

void comp::footage_fill ( const media::picture& from, draw::canvas& out, int32_t space ) {
	int32_t used = space >= 0 && space < media::space_count ? space : 0;
	media::curve transfer = media::spaces [ used ].transfer;
	bool moved = media::spaces [ used ].primaries != media::spaces [ draw::working_now.space ].primaries;
	footage_fill_job job;

	for ( int32_t i = 0; i < 256; i++ )
		job.decode [ i ] = transfer == media::curve::SRGB ? draw::to_linear ( static_cast < float > ( i ) / 255.0f ) : media::curve_decode ( transfer, static_cast < float > ( i ) / 255.0f );

	draw::working_import_matrix ( used, job.matrix );
	draw::canvas_size ( out, from.width, from.height );
	job.from = &from;
	job.out = &out;
	job.moved = moved;
	host::share_rows ( footage_fill_rows, &job, from.height );
}

void comp::footage_fill_rows ( void* context, int32_t first, int32_t last ) {
	footage_fill_job& job = *static_cast < footage_fill_job* > ( context );
	const uint8_t* in = job.from->rgba.data ( );
	float* out = job.out->rgba.data ( );
	int32_t width = job.from->width;

	for ( int32_t i = first * width; i < last * width; i++ ) {
		float alpha = static_cast < float > ( in [ i * 4 + 3 ] ) / 255.0f;
		float rgb [ 3 ] = { job.decode [ in [ i * 4 ] ], job.decode [ in [ i * 4 + 1 ] ], job.decode [ in [ i * 4 + 2 ] ] };

		if ( job.moved )
			base::matrix_apply ( job.matrix, rgb, rgb );

		out [ i * 4 ] = rgb [ 0 ] * alpha;
		out [ i * 4 + 1 ] = rgb [ 1 ] * alpha;
		out [ i * 4 + 2 ] = rgb [ 2 ] * alpha;
		out [ i * 4 + 3 ] = alpha;
	}
}

void comp::footage_floats ( draw::canvas& pixels, int32_t space ) {
	int32_t used = space >= 0 && space < media::space_count ? space : 1;
	media::curve transfer = media::spaces [ used ].transfer;
	bool moved = media::spaces [ used ].primaries != media::spaces [ draw::working_now.space ].primaries;
	float matrix [ 9 ];

	if ( transfer == media::curve::LINEAR && !moved )
		return;

	draw::working_import_matrix ( used, matrix );

	for ( int32_t i = 0; i < pixels.width * pixels.height; i++ ) {
		float* pixel = pixels.rgba.data ( ) + i * 4;
		float alpha = pixel [ 3 ];
		float rgb [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			rgb [ c ] = media::curve_decode ( transfer, alpha > 0.0f ? pixel [ c ] / alpha : 0.0f );

		if ( moved )
			base::matrix_apply ( matrix, rgb, rgb );

		for ( int32_t c = 0; c < 3; c++ )
			pixel [ c ] = rgb [ c ] * alpha;
	}
}

int32_t comp::footage_space_of ( const base::json& from ) {
	const char* name = base::json_text ( from, "space", "" );

	return name [ 0 ] ? media::space_find ( name ) : -1;
}

void comp::footage_hear ( footage& into, const media::sound& read ) {
	media::sound paired;

	into.heard_rate = read.rate;
	into.heard_channels = read.channels;
	media::sound_stereo ( read, paired );
	media::sound_resample ( paired, footage_rate, into.audio );
	into.peaks.clear ( );
	into.peaks.resize ( ( media::sound_frames ( into.audio ) + footage_peak_span - 1 ) / footage_peak_span );

	for ( int32_t i = 0; i < into.audio.samples.count ( ); i++ ) {
		float& peak = into.peaks [ i / 2 / footage_peak_span ];
		float value = into.audio.samples [ i ];

		peak = base::most ( peak, value < 0.0f ? -value : value );
	}
}

bool comp::footage_still ( const uint8_t* data, int64_t size, draw::canvas& out, int32_t space ) {
	media::picture image;

	if ( media::exr_is ( data, size ) ) {
		if ( !media::exr_read ( data, size, out.width, out.height, out.rgba ) )
			return false;

		footage_floats ( out, space );

		return true;
	}

	if ( size > 0 && ( data [ 0 ] == '<' || data [ 0 ] == 0xEF || draw::svg_blank ( static_cast < char > ( data [ 0 ] ) ) ) && draw::svg_is ( data, size ) )
		return draw::svg_read ( data, size, out );

	bool read = media::jpeg_is ( data, size ) ? media::jpeg_read ( data, size, image ) : media::psd_is ( data, size ) ? media::psd_read ( data, size, image ) : media::tiff_is ( data, size ) ? media::tiff_read ( data, size, image ) : media::webp_is ( data, size ) ? media::webp_read ( data, size, image ) : media::png_read ( data, size, image );

	if ( !read || image.width < 1 || image.height < 1 ) {
		if ( !plugins::plugin_import_still ( data, size, out ) )
			return false;

		footage_floats ( out, space >= 0 ? space : 0 );

		return true;
	}

	footage_fill ( image, out, space );

	return true;
}

void comp::footage_numbered ( const char* pattern, int32_t number, base::writer& out ) {
	for ( int32_t i = 0; pattern [ i ]; ) {
		if ( pattern [ i ] != '#' ) {
			out.letter ( pattern [ i++ ] );

			continue;
		}

		int32_t wide = 0;
		int32_t digits = 1;

		while ( pattern [ i ] == '#' ) {
			wide++;
			i++;
		}

		for ( int32_t left = number / 10; left > 0; left /= 10 )
			digits++;

		for ( int32_t place = base::most ( wide, digits ) - 1; place >= 0; place-- ) {
			int32_t shown = number;

			for ( int32_t step = 0; step < place; step++ )
				shown /= 10;

			out.letter ( static_cast < char > ( '0' + shown % 10 ) );
		}
	}
}

bool comp::footage_load_stills ( footage& into, const char* pattern ) {
	base::list < uint8_t > file;
	int32_t first = 0;

	for ( ; first < 2; first++ ) {
		base::writer name;

		footage_numbered ( pattern, first, name );

		if ( host::read_file ( name.get ( ), file ) )
			break;
	}

	if ( first > 1 || !footage_still ( file.data ( ), file.count ( ), into.pixels, into.space ) )
		return false;

	into.film = media::film { };
	into.film.stills = true;
	into.film.rate = footage_still_rate;
	into.film.width = into.pixels.width;
	into.film.height = into.pixels.height;

	for ( int32_t number = first; ; number++ ) {
		base::writer name;

		footage_numbered ( pattern, number, name );

		if ( number > first && !host::read_file ( name.get ( ), file ) )
			break;

		if ( file.empty ( ) || static_cast < int64_t > ( into.film.file.count ( ) ) + file.count ( ) > footage_still_room )
			break;

		media::film_frame& made = into.film.frames.emplace ( );

		made.at = into.film.file.count ( );
		made.size = file.count ( );
		into.film.file.reserve ( made.at + made.size );

		for ( int32_t i = 0; i < made.size; i++ )
			into.film.file.push ( file [ i ] );
	}

	into.missing = false;

	return true;
}

bool comp::footage_load_layer ( footage& into, const char* path, int32_t split ) {
	base::list < uint8_t > file;
	base::writer name;
	media::psd_document document;
	int64_t index = 0;

	for ( int32_t i = 0; i < split; i++ )
		name.letter ( path [ i ] );

	if ( !base::parse_whole ( path + split + 1, index ) || !host::read_file ( name.get ( ), file ) || !media::psd_layers_read ( file.data ( ), file.count ( ), document, true ) )
		return false;

	if ( index < 0 || index >= document.layers.count ( ) || document.layers [ static_cast < int32_t > ( index ) ].pixels.width < 1 )
		return false;

	footage_fill ( document.layers [ static_cast < int32_t > ( index ) ].pixels, into.pixels, into.space );
	into.missing = false;

	return true;
}

bool comp::footage_linked ( ) {
	for ( const footage& each : project_now.media )
		if ( !each.model.points.empty ( ) )
			return true;

	return false;
}

int32_t comp::footage_refresh ( ) {
	int32_t changed = 0;

	for ( footage& each : project_now.media ) {
		if ( each.model.points.empty ( ) || each.path.empty ( ) )
			continue;

		int64_t stamp = host::file_stamp ( each.path.get ( ) );

		if ( stamp < 0 || stamp == each.stamp )
			continue;

		footage fresh;

		if ( !footage_load ( fresh, each.path.get ( ) ) || fresh.model.points.empty ( ) )
			continue;

		each.model = fresh.model;
		each.stamp = fresh.stamp;
		changed++;
	}

	if ( changed )
		project_stamp++;

	return changed;
}

bool comp::footage_load ( footage& into, const char* path ) {
	base::list < uint8_t > file;
	media::picture image;

	into.path = base::text ( path );
	into.missing = true;
	into.working = draw::working_now.space;
	footage_cache_now.clear ( );

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '|' )
			return footage_load_layer ( into, path, i );

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '#' )
			return footage_load_stills ( into, path );

	if ( !host::read_file ( path, file ) )
		return false;

	if ( media::gltf_is ( file.data ( ), file.count ( ) ) ) {
		base::writer folder;
		int32_t cut = -1;

		for ( int32_t i = 0; path [ i ]; i++ )
			if ( path [ i ] == '/' || path [ i ] == '\\' )
				cut = i;

		for ( int32_t i = 0; i < cut; i++ )
			folder.letter ( path [ i ] );

		if ( !media::gltf_read ( file.data ( ), file.count ( ), folder.size ( ) ? folder.get ( ) : ".", into.model ) )
			return false;

		const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

		into.stamp = host::file_stamp ( path );
		draw::canvas_size ( into.pixels, 2, 2 );
		draw::canvas_clear ( into.pixels, clear );
		into.missing = false;

		return true;
	}

	bool lossless = media::flac_is ( file.data ( ), file.count ( ) );
	bool advanced = !lossless && media::aac_is ( file.data ( ), file.count ( ) );
	bool spoken = !lossless && media::ogg_is ( file.data ( ), file.count ( ) );
	bool mpeg = !lossless && !advanced && !spoken && !media::wav_is ( file.data ( ), file.count ( ) ) && media::mp3_is ( file.data ( ), file.count ( ) );

	if ( lossless || advanced || spoken || mpeg || media::wav_is ( file.data ( ), file.count ( ) ) ) {
		media::sound read;
		bool decoded = lossless ? media::flac_read ( file.data ( ), file.count ( ), read ) : advanced ? media::aac_read ( file.data ( ), file.count ( ), read ) : spoken ? media::ogg_read ( file.data ( ), file.count ( ), read ) : mpeg ? media::mp3_read ( file.data ( ), file.count ( ), read ) : media::wav_read ( file.data ( ), file.count ( ), read );

		if ( !decoded || read.samples.empty ( ) )
			return false;

		footage_hear ( into, read );
		into.missing = false;

		return true;
	}

	bool moving = media::webp_animated ( file.data ( ), file.count ( ) );

	if ( moving || media::gif_is ( file.data ( ), file.count ( ) ) ) {
		if ( !( moving ? media::webp_movie_read ( file.data ( ), file.count ( ), into.film ) : media::gif_read ( file.data ( ), file.count ( ), into.film ) ) || !media::film_picture ( into.film, 0, image ) ) {
			into.film = media::film { };

			return false;
		}

		if ( into.film.frames.count ( ) == 1 )
			into.film.frames.clear ( );

		footage_fill ( image, into.pixels, into.space );
		into.missing = false;

		return true;
	}

	bool quick = media::mov_is ( file.data ( ), file.count ( ) );
	bool boxed = media::mkv_is ( file.data ( ), file.count ( ) );
	bool packaged = media::mxf_is ( file.data ( ), file.count ( ) );
	bool streamed = media::ivf_is ( file.data ( ), file.count ( ) );

	if ( quick || boxed || packaged || streamed || media::avi_is ( file.data ( ), file.count ( ) ) ) {
		into.film.file = static_cast < base::list < uint8_t >&& > ( file );

		if ( !( streamed ? media::ivf_read ( into.film ) : packaged ? media::mxf_read ( into.film ) : boxed ? media::mkv_read ( into.film ) : quick ? media::mov_read ( into.film ) : media::avi_read ( into.film ) ) || !media::film_picture ( into.film, 0, image ) ) {
			media::sound heard = static_cast < media::sound&& > ( into.film.audio );
			bool sound_only = into.film.frames.empty ( );

			into.film = media::film { };

			if ( sound_only && !heard.samples.empty ( ) ) {
				footage_hear ( into, heard );
				into.missing = false;

				return true;
			}

			return false;
		}

		if ( !into.film.audio.samples.empty ( ) )
			footage_hear ( into, into.film.audio );

		into.film.audio = media::sound { };
		into.film.audio.samples.clear ( );
		footage_fill ( image, into.pixels, into.space );
		into.missing = false;

		return true;
	}

	if ( plugins::plugin_import_movie ( file, into.film ) ) {
		bool rough = false;

		if ( !footage_picture ( into, 0, image, rough ) ) {
			into.film = media::film { };

			return false;
		}

		footage_fill ( image, into.pixels, into.space );
		into.missing = false;

		return true;
	}

	if ( file.count ( ) > 4 && file [ 0 ] != 0x89 && !media::jpeg_is ( file.data ( ), file.count ( ) ) && media::cube_is ( file.data ( ), file.count ( ) ) ) {
		if ( !media::cube_read ( file.data ( ), file.count ( ), into.look ) )
			return false;

		into.missing = false;

		return true;
	}

	if ( !footage_still ( file.data ( ), file.count ( ), into.pixels, into.space ) )
		return false;

	into.missing = false;

	return true;
}

double comp::footage_length ( const footage& from ) {
	if ( !from.film.frames.empty ( ) && from.film.rate > 0.0 )
		return static_cast < double > ( from.film.frames.count ( ) ) / from.film.rate;

	return media::sound_length ( from.audio );
}

void comp::footage_fill_half ( const media::picture& from, draw::canvas& out, int32_t space ) {
	int32_t used = space >= 0 && space < media::space_count ? space : 0;
	media::curve transfer = media::spaces [ used ].transfer;
	footage_fill_job job;

	for ( int32_t i = 0; i < 256; i++ )
		job.decode [ i ] = transfer == media::curve::SRGB ? draw::to_linear ( static_cast < float > ( i ) / 255.0f ) : media::curve_decode ( transfer, static_cast < float > ( i ) / 255.0f );

	draw::working_import_matrix ( used, job.matrix );
	draw::canvas_size ( out, from.width / 2, from.height / 2 );
	job.from = &from;
	job.out = &out;
	job.moved = media::spaces [ used ].primaries != media::spaces [ draw::working_now.space ].primaries;
	host::share_rows ( footage_half_rows, &job, out.height );
}

void comp::footage_half_rows ( void* context, int32_t first, int32_t last ) {
	footage_fill_job& job = *static_cast < footage_fill_job* > ( context );
	const uint8_t* in = job.from->rgba.data ( );
	float* out = job.out->rgba.data ( );
	int32_t wide = job.from->width;
	int32_t half = job.out->width;

	for ( int32_t y = first; y < last; y++ ) {
		for ( int32_t x = 0; x < half; x++ ) {
			float sum [ 4 ] = { };

			for ( int32_t k = 0; k < 4; k++ ) {
				const uint8_t* pixel = in + ( static_cast < int64_t > ( y * 2 + k / 2 ) * wide + x * 2 + k % 2 ) * 4;
				float alpha = static_cast < float > ( pixel [ 3 ] ) / 255.0f;
				float rgb [ 3 ] = { job.decode [ pixel [ 0 ] ], job.decode [ pixel [ 1 ] ], job.decode [ pixel [ 2 ] ] };

				if ( job.moved )
					base::matrix_apply ( job.matrix, rgb, rgb );

				sum [ 0 ] += rgb [ 0 ] * alpha;
				sum [ 1 ] += rgb [ 1 ] * alpha;
				sum [ 2 ] += rgb [ 2 ] * alpha;
				sum [ 3 ] += alpha;
			}

			float* target = out + ( static_cast < int64_t > ( y ) * half + x ) * 4;

			for ( int32_t c = 0; c < 4; c++ )
				target [ c ] = sum [ c ] * 0.25f;
		}
	}
}

bool comp::footage_picture ( const footage& from, int32_t frame, media::picture& image, bool& rough ) {
	if ( from.film.plugin >= 0 ) {
		rough = false;

		return plugins::plugin_movie_picture ( from.film, frame, image );
	}

	media::avc_quick_now.wanted = footage_scratch_now.quick;
	media::avc_quick_now.rough = false;

	bool got = media::film_picture ( from.film, frame, image );

	rough = got && media::avc_quick_now.rough;
	media::avc_quick_now.wanted = false;
	media::avc_quick_now.rough = false;
	footage_scratch_now.rough = footage_scratch_now.rough || rough;

	return got;
}

const draw::canvas* comp::footage_half_frame ( const footage& from, double seconds ) {
	media::picture& image = footage_scratch_now.image;

	if ( from.film.frames.empty ( ) || from.film.stills || from.film.width < 4 || from.film.height < 4 )
		return nullptr;

	int32_t frame = base::clamp ( static_cast < int32_t > ( base::most ( seconds, 0.0 ) * from.film.rate + 0.0001 ), 0, from.film.frames.count ( ) - 1 );

	for ( const footage_shown& each : footage_cache_now )
		if ( each.id == from.id && each.frame == frame && !each.proxy && each.half )
			return &each.pixels;

	bool rough = false;

	if ( !footage_picture ( from, frame, image, rough ) || image.width != from.film.width || image.height != from.film.height )
		return nullptr;

	if ( footage_cache_now.count ( ) < footage_kept )
		footage_cache_now.emplace ( );

	footage_shown& slot = footage_cache_now [ footage_cache_next % footage_cache_now.count ( ) ];

	footage_cache_next = ( footage_cache_next + 1 ) % footage_kept;
	slot.id = from.id;
	slot.frame = rough ? -1 : frame;
	slot.proxy = false;
	slot.half = true;
	footage_fill_half ( image, slot.pixels, from.space );

	return &slot.pixels;
}

const draw::canvas& comp::footage_frame ( const footage& from, double seconds ) {
	media::picture& image = footage_scratch_now.image;

	if ( from.film.frames.empty ( ) )
		return from.pixels;

	int32_t frame = base::clamp ( static_cast < int32_t > ( base::most ( seconds, 0.0 ) * from.film.rate + 0.0001 ), 0, from.film.frames.count ( ) - 1 );

	for ( const footage_shown& each : footage_cache_now )
		if ( each.id == from.id && each.frame == frame && !each.proxy && !each.half )
			return each.pixels;

	if ( footage_cache_now.count ( ) < footage_kept )
		footage_cache_now.emplace ( );

	footage_shown& slot = footage_cache_now [ footage_cache_next % footage_cache_now.count ( ) ];

	footage_cache_next = ( footage_cache_next + 1 ) % footage_kept;
	slot.id = from.id;
	slot.frame = frame;
	slot.proxy = false;
	slot.half = false;

	if ( from.film.stills && footage_still ( from.film.file.data ( ) + from.film.frames [ frame ].at, from.film.frames [ frame ].size, slot.pixels, from.space ) && slot.pixels.width == from.film.width && slot.pixels.height == from.film.height )
		return slot.pixels;

	bool rough = false;

	if ( !from.film.stills && footage_picture ( from, frame, image, rough ) && image.width == from.film.width && image.height == from.film.height ) {
		footage_fill ( image, slot.pixels, from.space );
		slot.frame = rough ? -1 : frame;
	} else {
		slot.pixels.width = from.pixels.width;
		slot.pixels.height = from.pixels.height;
		slot.pixels.rgba = from.pixels.rgba;
	}

	return slot.pixels;
}

float comp::footage_peak ( const footage& from, double begin, double end ) {
	double per_second = static_cast < double > ( footage_rate ) / static_cast < double > ( footage_peak_span );
	int32_t first = static_cast < int32_t > ( base::most ( begin, 0.0 ) * per_second );
	int32_t last = static_cast < int32_t > ( base::most ( end, 0.0 ) * per_second );
	float peak = 0.0f;

	for ( int32_t i = first; i <= last && i < from.peaks.count ( ); i++ )
		peak = base::most ( peak, from.peaks [ i ] );

	return peak;
}

void comp::footage_name ( const char* path, base::text& out ) {
	int32_t begin = 0;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == '/' || path [ i ] == '\\' )
			begin = i + 1;

	out = base::text ( path + begin );
}

void comp::footage_write ( const footage& from, base::json& out ) {
	base::json_put ( out, "id", static_cast < double > ( from.id ) );
	base::json_put ( out, "name", from.name.get ( ) );
	base::json_put ( out, "path", from.path.get ( ) );

	if ( from.film.stills )
		base::json_put ( out, "rate", from.film.rate );

	if ( from.space >= 0 )
		base::json_put ( out, "space", media::spaces [ from.space ].name );

	if ( !from.proxy_path.empty ( ) ) {
		base::json_put ( out, "proxy", from.proxy_path.get ( ) );
		base::json_put ( out, "proxy_size", static_cast < double > ( from.proxy_size ) );
	}
}

void comp::footage_read ( const base::json& from, footage& out ) {
	out = footage { };
	out.id = static_cast < uint64_t > ( base::json_number ( from, "id", 0.0 ) );
	out.space = footage_space_of ( from );
	footage_load ( out, base::json_text ( from, "path", "" ) );
	out.name = base::text ( base::json_text ( from, "name", "" ) );

	if ( out.film.stills )
		out.film.rate = base::clamp ( base::json_number ( from, "rate", footage_still_rate ), 1.0, 240.0 );

	const char* proxy = base::json_text ( from, "proxy", "" );

	if ( proxy [ 0 ] && proxy_attach ( out, proxy ) )
		out.proxy_size = static_cast < int32_t > ( base::json_number ( from, "proxy_size", 2.0 ) );
}