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
	{ "mxf_dnxhr", "MXF DNxHR HQ", "mxf", "dnxhr_hq", ".mxf", "OP1a" },
	{ "mov_jpeg", "QuickTime JPEG", "mov", "jpeg", ".mov", "" },
	{ "avi", "AVI JPEG", "avi", "jpeg", ".avi", "" },
	{ "gif", "Animated GIF", "gif", "jpeg", ".gif", "256 colors" },
	{ "png", "PNG sequence", "png", "jpeg", "_####.png", "Lossless" },
	{ "jpg", "JPEG sequence", "jpg", "jpeg", "_####.jpg", "" },
	{ "exr", "OpenEXR sequence", "exr", "jpeg", "_####.exr", "Linear half float" },
	{ "tif", "TIFF sequence", "tif", "jpeg", "_####.tif", "Lossless" }
};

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