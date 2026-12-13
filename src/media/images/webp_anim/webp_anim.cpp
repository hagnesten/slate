#include "media/images/webp_anim/webp_anim.h"
#include "base/math/math.h"

uint32_t media::webp_u24 ( const uint8_t* at ) {
	return static_cast < uint32_t > ( at [ 0 ] ) | static_cast < uint32_t > ( at [ 1 ] ) << 8 | static_cast < uint32_t > ( at [ 2 ] ) << 16;
}

bool media::webp_animated ( const uint8_t* data, int64_t size ) {
	if ( !webp_is ( data, size ) || size < 30 || !webp_named ( data + 12, "VP8X" ) )
		return false;

	return ( data [ 20 ] & 0x02 ) != 0;
}

bool media::webp_movie_read ( const uint8_t* data, int64_t size, film& out ) {
	base::list < uint8_t > canvas;
	int64_t total = 0;
	int64_t at = 12;

	out = film ( );
	out.frames.clear ( );
	out.file.clear ( );

	if ( !webp_animated ( data, size ) )
		return false;

	out.width = static_cast < int32_t > ( webp_u24 ( data + 24 ) ) + 1;
	out.height = static_cast < int32_t > ( webp_u24 ( data + 27 ) ) + 1;

	if ( out.width > webp_side_limit || out.height > webp_side_limit || static_cast < int64_t > ( out.width ) * out.height > 67108864 )
		return false;

	canvas.resize ( out.width * out.height * 4 );

	while ( at + 8 <= size ) {
		int64_t bytes = webp_chunk_size ( data + at );

		if ( bytes < 0 || at + 8 + bytes > size )
			break;

		if ( webp_named ( data + at, "ANMF" ) && bytes >= 16 ) {
			const uint8_t* head = data + at + 8;
			int32_t left = static_cast < int32_t > ( webp_u24 ( head ) ) * 2;
			int32_t top = static_cast < int32_t > ( webp_u24 ( head + 3 ) ) * 2;
			int32_t duration = static_cast < int32_t > ( webp_u24 ( head + 12 ) );
			bool overwrite = ( head [ 15 ] & 0x02 ) != 0;
			bool dispose = ( head [ 15 ] & 0x01 ) != 0;
			picture frame;

			if ( !webp_frame ( data, at + 8 + 16, at + 8 + bytes, frame ) )
				return false;

			for ( int32_t y = 0; y < frame.height && top + y < out.height; y++ ) {
				for ( int32_t x = 0; x < frame.width && left + x < out.width; x++ ) {
					const uint8_t* from = frame.rgba.data ( ) + ( y * frame.width + x ) * 4;
					uint8_t* into = canvas.data ( ) + ( ( top + y ) * out.width + left + x ) * 4;
					int32_t a = from [ 3 ];

					if ( overwrite || a == 255 || into [ 3 ] == 0 ) {
						into [ 0 ] = from [ 2 ];
						into [ 1 ] = from [ 1 ];
						into [ 2 ] = from [ 0 ];
						into [ 3 ] = static_cast < uint8_t > ( a );

						continue;
					}

					int32_t under = into [ 3 ] * ( 255 - a ) / 255;
					int32_t sum = a + under;

					into [ 0 ] = static_cast < uint8_t > ( sum ? ( from [ 2 ] * a + into [ 0 ] * under ) / sum : 0 );
					into [ 1 ] = static_cast < uint8_t > ( sum ? ( from [ 1 ] * a + into [ 1 ] * under ) / sum : 0 );
					into [ 2 ] = static_cast < uint8_t > ( sum ? ( from [ 0 ] * a + into [ 2 ] * under ) / sum : 0 );
					into [ 3 ] = static_cast < uint8_t > ( sum );
				}
			}

			if ( static_cast < int64_t > ( out.file.count ( ) ) + canvas.count ( ) > 1073741824 )
				break;

			film_frame& made = out.frames.emplace ( );

			made.at = out.file.count ( );
			made.size = canvas.count ( );
			out.file.resize ( out.file.count ( ) + made.size );
			base::copy ( out.file.data ( ) + made.at, canvas.data ( ), static_cast < size_t > ( made.size ) );
			total += duration > 0 ? duration : 100;

			for ( int32_t y = 0; dispose && y < frame.height && top + y < out.height; y++ )
				for ( int32_t x = 0; x < frame.width && left + x < out.width; x++ )
					for ( int32_t c = 0; c < 4; c++ )
						canvas [ ( ( top + y ) * out.width + left + x ) * 4 + c ] = 0;
		}

		at += 8 + bytes + ( bytes & 1 );
	}

	if ( out.frames.empty ( ) )
		return false;

	out.raw = true;
	out.upright = true;
	out.clear = true;
	out.bits = 32;
	out.rate = static_cast < double > ( out.frames.count ( ) ) * 1000.0 / static_cast < double > ( base::most ( total, static_cast < int64_t > ( 1 ) ) );

	return true;
}