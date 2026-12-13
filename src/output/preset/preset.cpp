#include "output/preset/preset.h"
#include "base/strings/strings.h"

output::preset_state output::preset_now;

const output::preset_kind output::preset_kinds [ preset_count ] = {
	{ "mp4", "MP4 H.264", "mp4", "h264", ".mp4", "" },
	{ "mov_h264", "QuickTime H.264", "mov", "h264", ".mov", "" },
	{ "mov_prores", "QuickTime ProRes 422 HQ", "mov", "prores_hq", ".mov", "10-bit" },
	{ "mov_prores4444", "QuickTime ProRes 4444", "mov", "prores_4444", ".mov", "10-bit with alpha" },
	{ "mov_dnxhr", "QuickTime DNxHR HQ", "mov", "dnxhr_hq", ".mov", "" },
	{ "mkv", "Matroska H.264", "mkv", "h264", ".mkv", "" },
	{ "webm", "WebM VP8, no sound", "webm", "vp8", ".webm", "" },
	{ "mxf_dnxhr", "MXF DNxHR HQ", "mxf", "dnxhr_hq", ".mxf", "OP1a" },
	{ "mov_jpeg", "QuickTime JPEG", "mov", "jpeg", ".mov", "" },
	{ "avi", "AVI JPEG", "avi", "jpeg", ".avi", "" },
	{ "gif", "Animated GIF", "gif", "jpeg", ".gif", "256 colors" },
	{ "png", "PNG sequence", "png", "jpeg", "_####.png", "Lossless" },
	{ "jpg", "JPEG sequence", "jpg", "jpeg", "_####.jpg", "" },
	{ "exr", "OpenEXR sequence", "exr", "jpeg", "_####.exr", "Linear half float" },
	{ "tif", "TIFF sequence", "tif", "jpeg", "_####.tif", "Lossless" }
};

const output::resolution_choice output::resolution_choices [ resolution_count ] = {
	{ "comp", "Composition", 0, 0 },
	{ "4k", "3840 x 2160", 3840, 2160 },
	{ "1440p", "2560 x 1440", 2560, 1440 },
	{ "1080p", "1920 x 1080", 1920, 1080 },
	{ "720p", "1280 x 720", 1280, 720 },
	{ "vertical", "1080 x 1920", 1080, 1920 },
	{ "square", "1080 x 1080", 1080, 1080 }
};

const double output::rate_choices [ rate_count ] = { 0.0, 23.976, 24.0, 25.0, 29.97, 30.0, 50.0, 60.0 };

const char* const output::fit_names [ 3 ] = { "fit", "fill", "stretch" };

int32_t output::resolution_find ( const char* key ) {
	for ( int32_t i = 0; i < resolution_count; i++ )
		if ( base::equal_loose ( resolution_choices [ i ].key, key ) )
			return i;

	return -1;
}

int32_t output::resolution_index ( int32_t width, int32_t height ) {
	for ( int32_t i = 0; i < resolution_count; i++ )
		if ( resolution_choices [ i ].width == width && resolution_choices [ i ].height == height )
			return i;

	return -1;
}

int32_t output::rate_index ( double rate ) {
	for ( int32_t i = 0; i < rate_count; i++ )
		if ( rate_choices [ i ] - rate < 0.0005 && rate - rate_choices [ i ] < 0.0005 )
			return i;

	return -1;
}

int32_t output::fit_find ( const char* name ) {
	for ( int32_t i = 0; i < 3; i++ )
		if ( base::equal_loose ( fit_names [ i ], name ) )
			return i;

	return -1;
}

int32_t output::preset_find ( const char* key ) {
	for ( int32_t i = 0; i < preset_count; i++ )
		if ( base::equal ( preset_kinds [ i ].key, key ) )
			return i;

	return -1;
}

void output::preset_path ( const char* folder, const char* name, int32_t kind, base::writer& out ) {
	int32_t size = base::length ( folder );

	out.add ( folder );

	if ( size > 0 && folder [ size - 1 ] != '/' && folder [ size - 1 ] != '\\' )
		out.letter ( '/' );

	for ( int32_t i = 0; name [ i ]; i++ ) {
		char each = name [ i ];
		bool plain = ( each >= 'a' && each <= 'z' ) || ( each >= 'A' && each <= 'Z' ) || ( each >= '0' && each <= '9' ) || each == '-' || each == '_';

		out.letter ( plain ? each : '_' );
	}

	if ( !name [ 0 ] )
		out.add ( "movie" );

	out.add ( preset_kinds [ kind ].ending );
}

void output::preset_reset ( ) {
	preset_now = preset_state { };
}