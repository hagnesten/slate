#include "media/video/ivf/ivf.h"

bool media::ivf_is ( const uint8_t* data, int64_t size ) {
	return size >= 32 && data [ 0 ] == 'D' && data [ 1 ] == 'K' && data [ 2 ] == 'I' && data [ 3 ] == 'F';
}

bool media::ivf_read ( film& into ) {
	const uint8_t* data = into.file.data ( );
	int64_t size = into.file.count ( );

	into.frames.clear ( );
	into.setup.clear ( );
	into.audio = sound ( );
	into.raw = false;
	into.vp8 = false;
	into.vp9 = false;
	into.hevc = false;
	into.av1 = false;

	if ( !ivf_is ( data, size ) )
		return false;

	into.av1 = avi_named ( data + 8, "AV01" );
	into.vp9 = avi_named ( data + 8, "VP90" );
	into.vp8 = avi_named ( data + 8, "VP80" );

	if ( !into.av1 && !into.vp9 && !into.vp8 )
		return false;

	into.width = static_cast < int32_t > ( avi_number ( data + 12, 2 ) );
	into.height = static_cast < int32_t > ( avi_number ( data + 14, 2 ) );

	uint32_t rate = avi_number ( data + 16, 4 );
	uint32_t scale = avi_number ( data + 20, 4 );

	into.rate = rate > 0 && scale > 0 ? static_cast < double > ( rate ) / static_cast < double > ( scale ) : 30.0;

	int64_t at = avi_number ( data + 6, 2 );

	if ( at < 32 )
		at = 32;

	while ( at + 12 <= size ) {
		int64_t bytes = avi_number ( data + at, 4 );

		at += 12;

		if ( bytes <= 0 || at + bytes > size || at > 0x7FFFFFF0 )
			break;

		film_frame& made = into.frames.emplace ( );

		made.at = static_cast < int32_t > ( at );
		made.size = static_cast < int32_t > ( bytes );
		at += bytes;
	}

	return !into.frames.empty ( ) && into.width > 0 && into.height > 0;
}