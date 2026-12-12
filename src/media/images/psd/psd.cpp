#include "media/images/psd/psd.h"
#include "media/images/tiff/tiff.h"
#include "base/math/math.h"

bool media::psd_is ( const uint8_t* data, int64_t size ) {
	return size > 30 && data [ 0 ] == '8' && data [ 1 ] == 'B' && data [ 2 ] == 'P' && data [ 3 ] == 'S' && data [ 4 ] == 0 && data [ 5 ] == 1;
}

uint32_t media::psd_number ( psd_reader& from, int32_t bytes ) {
	uint32_t value = 0;

	if ( from.at < 0 || from.at + bytes > from.size ) {
		from.failed = true;

		return 0;
	}

	for ( int32_t i = 0; i < bytes; i++ )
		value = ( value << 8 ) | from.data [ from.at + i ];

	from.at += bytes;

	return value;
}

void media::psd_put ( base::list < uint8_t >& out, uint32_t value, int32_t bytes ) {
	for ( int32_t i = bytes - 1; i >= 0; i-- )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );
}

bool media::psd_read ( const uint8_t* data, int64_t size, picture& out ) {
	psd_reader from;
	base::list < uint8_t > planes;
	base::list < uint8_t > line;

	if ( !psd_is ( data, size ) )
		return false;

	from.data = data;
	from.size = size;
	from.at = 12;
	from.parts = static_cast < int32_t > ( psd_number ( from, 2 ) );
	from.height = static_cast < int32_t > ( psd_number ( from, 4 ) );
	from.width = static_cast < int32_t > ( psd_number ( from, 4 ) );
	from.depth = static_cast < int32_t > ( psd_number ( from, 2 ) );
	from.mode = static_cast < int32_t > ( psd_number ( from, 2 ) );

	for ( int32_t i = 0; i < 3; i++ ) {
		uint32_t skipped = psd_number ( from, 4 );

		from.at += skipped;
	}

	int32_t packing = static_cast < int32_t > ( psd_number ( from, 2 ) );
	int32_t colors = from.mode == 1 ? 1 : from.mode == 3 ? 3 : from.mode == 4 ? 4 : 0;
	int32_t wide = from.depth / 8;

	if ( from.failed || from.at > size || from.width < 1 || from.height < 1 || from.width > psd_side_limit || from.height > psd_side_limit )
		return false;

	if ( !colors || from.parts < colors || from.parts > 56 || ( from.depth != 8 && from.depth != 16 ) || packing < 0 || packing > 1 )
		return false;

	int32_t kept = base::least ( from.parts, colors + 1 );
	int32_t row = from.width * wide;
	int64_t plane = static_cast < int64_t > ( row ) * from.height;

	if ( plane * kept > 0x7FFFFFF0 )
		return false;

	planes.resize ( static_cast < int32_t > ( plane * kept ) );

	if ( packing == 0 ) {
		if ( from.at + plane * kept > size )
			return false;

		for ( int64_t i = 0; i < plane * kept; i++ )
			planes [ static_cast < int32_t > ( i ) ] = data [ from.at + i ];
	} else {
		int64_t counts = from.at;
		int64_t body = counts + static_cast < int64_t > ( from.parts ) * from.height * 2;

		for ( int32_t i = 0; i < kept * from.height; i++ ) {
			from.at = counts + static_cast < int64_t > ( i ) * 2;

			int32_t bytes = static_cast < int32_t > ( psd_number ( from, 2 ) );

			if ( from.failed || body + bytes > size )
				return false;

			line.clear ( );
			tiff_unpack_bits ( data + body, bytes, line, row );

			if ( line.count ( ) < row )
				return false;

			for ( int32_t x = 0; x < row; x++ )
				planes [ i * row + x ] = line [ x ];

			body += bytes;
		}
	}

	out.width = from.width;
	out.height = from.height;
	out.rgba.resize ( from.width * from.height * 4 );

	for ( int32_t i = 0; i < from.width * from.height; i++ ) {
		uint8_t part [ 5 ] = { 0, 0, 0, 255, 255 };

		for ( int32_t each = 0; each < kept; each++ )
			part [ each ] = planes [ static_cast < int32_t > ( plane * each ) + i * wide ];

		uint8_t* pixel = out.rgba.data ( ) + i * 4;

		if ( colors == 1 ) {
			pixel [ 0 ] = part [ 0 ];
			pixel [ 1 ] = part [ 0 ];
			pixel [ 2 ] = part [ 0 ];
			pixel [ 3 ] = kept > 1 ? part [ 1 ] : 255;
		} else if ( colors == 3 ) {
			pixel [ 0 ] = part [ 0 ];
			pixel [ 1 ] = part [ 1 ];
			pixel [ 2 ] = part [ 2 ];
			pixel [ 3 ] = kept > 3 ? part [ 3 ] : 255;
		} else {
			pixel [ 0 ] = static_cast < uint8_t > ( ( part [ 0 ] * part [ 3 ] + 127 ) / 255 );
			pixel [ 1 ] = static_cast < uint8_t > ( ( part [ 1 ] * part [ 3 ] + 127 ) / 255 );
			pixel [ 2 ] = static_cast < uint8_t > ( ( part [ 2 ] * part [ 3 ] + 127 ) / 255 );
			pixel [ 3 ] = kept > 4 ? part [ 4 ] : 255;
		}
	}

	return true;
}

bool media::psd_write ( const picture& from, base::list < uint8_t >& out ) {
	if ( from.width < 1 || from.height < 1 || from.width > psd_side_limit || from.height > psd_side_limit || from.rgba.count ( ) < from.width * from.height * 4 )
		return false;

	out.clear ( );
	psd_put ( out, 0x38425053u, 4 );
	psd_put ( out, 1, 2 );
	psd_put ( out, 0, 4 );
	psd_put ( out, 0, 2 );
	psd_put ( out, 4, 2 );
	psd_put ( out, static_cast < uint32_t > ( from.height ), 4 );
	psd_put ( out, static_cast < uint32_t > ( from.width ), 4 );
	psd_put ( out, 8, 2 );
	psd_put ( out, 3, 2 );
	psd_put ( out, 0, 4 );
	psd_put ( out, 0, 4 );
	psd_put ( out, 0, 4 );
	psd_put ( out, 0, 2 );

	for ( int32_t part = 0; part < 4; part++ )
		for ( int32_t i = 0; i < from.width * from.height; i++ )
			out.push ( from.rgba [ i * 4 + part ] );

	return true;
}