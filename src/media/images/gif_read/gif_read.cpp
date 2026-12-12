#include "media/images/gif_read/gif_read.h"
#include "base/math/math.h"

bool media::gif_is ( const uint8_t* data, int64_t size ) {
	return size > 13 && data [ 0 ] == 'G' && data [ 1 ] == 'I' && data [ 2 ] == 'F' && data [ 3 ] == '8' && ( data [ 4 ] == '7' || data [ 4 ] == '9' ) && data [ 5 ] == 'a';
}

bool media::gif_unpack ( const base::list < uint8_t >& packed, int32_t start_bits, base::list < uint8_t >& out, int32_t wanted ) {
	gif_table* table = new ( base::allocate ( sizeof ( gif_table ) ) ) gif_table ( );
	int32_t clear = 1 << start_bits;
	int32_t stop = clear + 1;
	int32_t next = clear + 2;
	int32_t bits = start_bits + 1;
	int32_t previous = -1;
	uint32_t held = 0;
	int32_t have = 0;
	int32_t at = 0;
	bool fine = start_bits >= 1 && start_bits <= 8;

	out.clear ( );
	out.reserve ( wanted );

	while ( fine && out.count ( ) < wanted ) {
		while ( have < bits && at < packed.count ( ) ) {
			held |= static_cast < uint32_t > ( packed [ at++ ] ) << have;
			have += 8;
		}

		if ( have < bits )
			break;

		int32_t code = static_cast < int32_t > ( held & ( ( 1u << bits ) - 1u ) );

		held >>= bits;
		have -= bits;

		if ( code == clear ) {
			next = clear + 2;
			bits = start_bits + 1;
			previous = -1;

			continue;
		}

		if ( code == stop )
			break;

		if ( code > next || ( code == next && previous < 0 ) ) {
			fine = false;

			break;
		}

		int32_t depth = 0;
		int32_t walk = code;

		if ( code == next ) {
			walk = previous;
			depth = 1;
		}

		while ( walk >= clear && depth < 4096 ) {
			table->stack [ depth++ ] = table->last [ walk ];
			walk = table->before [ walk ];
		}

		table->stack [ depth++ ] = static_cast < uint8_t > ( walk );

		uint8_t first = static_cast < uint8_t > ( walk );

		if ( code == next )
			table->stack [ 0 ] = first;

		for ( int32_t i = depth - 1; i >= 0 && out.count ( ) < wanted; i-- )
			out.push ( table->stack [ i ] );

		if ( previous >= 0 && next < 4096 ) {
			table->before [ next ] = static_cast < uint16_t > ( previous );
			table->last [ next ] = first;
			next++;

			if ( next == ( 1 << bits ) && bits < 12 )
				bits++;
		}

		previous = code;
	}

	base::release ( table );

	return fine;
}

bool media::gif_read ( const uint8_t* data, int64_t size, film& out ) {
	uint32_t shared [ 256 ] = { };
	base::list < uint32_t > canvas;
	base::list < uint32_t > kept;
	base::list < uint8_t > packed;
	base::list < uint8_t > indexes;
	int32_t delay = 10;
	int32_t clear_index = -1;
	int32_t disposal = 0;
	int64_t hundredths = 0;

	out = film ( );
	out.frames.clear ( );
	out.file.clear ( );

	if ( !gif_is ( data, size ) )
		return false;

	out.width = data [ 6 ] | data [ 7 ] << 8;
	out.height = data [ 8 ] | data [ 9 ] << 8;

	if ( out.width < 1 || out.height < 1 || static_cast < int64_t > ( out.width ) * out.height > 67108864 )
		return false;

	int64_t at = 13;

	if ( data [ 10 ] & 0x80 ) {
		int32_t count = 2 << ( data [ 10 ] & 7 );

		for ( int32_t i = 0; i < count && at + 3 <= size; i++, at += 3 )
			shared [ i ] = 0xFF000000u | static_cast < uint32_t > ( data [ at ] ) << 16 | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | data [ at + 2 ];
	}

	canvas.resize ( out.width * out.height );

	while ( at < size ) {
		uint8_t kind = data [ at++ ];

		if ( kind == 0x3B )
			break;

		if ( kind == 0x21 ) {
			if ( at + 1 < size && data [ at ] == 0xF9 && data [ at + 1 ] == 4 && at + 6 <= size ) {
				disposal = ( data [ at + 2 ] >> 2 ) & 7;
				delay = data [ at + 3 ] | data [ at + 4 ] << 8;
				clear_index = data [ at + 2 ] & 1 ? data [ at + 5 ] : -1;
			}

			at++;

			while ( at < size && data [ at ] != 0 )
				at += data [ at ] + 1;

			at++;

			continue;
		}

		if ( kind != 0x2C || at + 9 > size )
			break;

		int32_t left = data [ at ] | data [ at + 1 ] << 8;
		int32_t top = data [ at + 2 ] | data [ at + 3 ] << 8;
		int32_t wide = data [ at + 4 ] | data [ at + 5 ] << 8;
		int32_t tall = data [ at + 6 ] | data [ at + 7 ] << 8;
		uint8_t flags = data [ at + 8 ];
		uint32_t local [ 256 ];
		const uint32_t* colors = shared;

		at += 9;

		if ( flags & 0x80 ) {
			int32_t count = 2 << ( flags & 7 );

			for ( int32_t i = 0; i < 256; i++ )
				local [ i ] = 0xFF000000u;

			for ( int32_t i = 0; i < count && at + 3 <= size; i++, at += 3 )
				local [ i ] = 0xFF000000u | static_cast < uint32_t > ( data [ at ] ) << 16 | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | data [ at + 2 ];

			colors = local;
		}

		if ( at >= size || wide < 1 || tall < 1 )
			break;

		int32_t start_bits = data [ at++ ];

		packed.clear ( );

		while ( at < size && data [ at ] != 0 ) {
			int32_t count = data [ at++ ];

			for ( int32_t i = 0; i < count && at < size; i++ )
				packed.push ( data [ at++ ] );
		}

		at++;

		if ( !gif_unpack ( packed, start_bits, indexes, wide * tall ) && indexes.empty ( ) )
			break;

		if ( disposal == 3 )
			kept = canvas;

		for ( int32_t i = 0; i < indexes.count ( ); i++ ) {
			int32_t row = i / wide;
			int32_t x = left + i % wide;

			if ( flags & 0x40 ) {
				int32_t first = ( tall + 7 ) / 8;
				int32_t second = ( tall + 3 ) / 8;
				int32_t third = ( tall + 1 ) / 4;

				row = row < first ? row * 8 : row < first + second ? ( row - first ) * 8 + 4 : row < first + second + third ? ( row - first - second ) * 4 + 2 : ( row - first - second - third ) * 2 + 1;
			}

			int32_t y = top + row;

			if ( x < out.width && y < out.height && indexes [ i ] != clear_index )
				canvas [ y * out.width + x ] = colors [ indexes [ i ] ];
		}

		if ( static_cast < int64_t > ( out.file.count ( ) ) + static_cast < int64_t > ( out.width ) * out.height * 4 > 1073741824 )
			break;

		film_frame& made = out.frames.emplace ( );

		made.at = out.file.count ( );
		made.size = out.width * out.height * 4;
		out.file.resize ( out.file.count ( ) + made.size );

		for ( int32_t i = 0; i < out.width * out.height; i++ ) {
			uint8_t* pixel = out.file.data ( ) + made.at + i * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( canvas [ i ] );
			pixel [ 1 ] = static_cast < uint8_t > ( canvas [ i ] >> 8 );
			pixel [ 2 ] = static_cast < uint8_t > ( canvas [ i ] >> 16 );
			pixel [ 3 ] = static_cast < uint8_t > ( canvas [ i ] >> 24 );
		}

		hundredths += delay > 1 ? delay : 10;

		if ( disposal == 3 && kept.count ( ) == canvas.count ( ) )
			canvas = kept;

		for ( int32_t y = top; disposal == 2 && y < top + tall && y < out.height; y++ )
			for ( int32_t x = left; x < left + wide && x < out.width; x++ )
				canvas [ y * out.width + x ] = 0;

		delay = 10;
		clear_index = -1;
		disposal = 0;
	}

	if ( out.frames.empty ( ) )
		return false;

	out.raw = true;
	out.upright = true;
	out.clear = true;
	out.bits = 32;
	out.rate = static_cast < double > ( out.frames.count ( ) ) * 100.0 / static_cast < double > ( hundredths );

	return true;
}