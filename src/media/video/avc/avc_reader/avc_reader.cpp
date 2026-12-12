#include "media/video/avc/avc_reader/avc_reader.h"

uint32_t media::avc_ue ( base::bits_in& from ) {
	int32_t zeros = 0;

	while ( zeros < 32 && base::bits_take ( from, 1 ) == 0 && !from.failed )
		zeros++;

	if ( zeros >= 32 || from.failed ) {
		from.failed = true;

		return 0;
	}

	return ( ( 1u << zeros ) - 1 ) + base::bits_take ( from, zeros );
}

int32_t media::avc_se ( base::bits_in& from ) {
	uint32_t code = avc_ue ( from );

	return code & 1 ? static_cast < int32_t > ( ( code + 1 ) >> 1 ) : -static_cast < int32_t > ( code >> 1 );
}

int32_t media::avc_te ( base::bits_in& from, int32_t top ) {
	if ( top > 1 )
		return static_cast < int32_t > ( avc_ue ( from ) );

	return base::bits_take ( from, 1 ) ? 0 : 1;
}

bool media::avc_more ( const base::bits_in& from ) {
	int64_t last = from.size * 8 - 1;

	while ( last >= from.at ) {
		if ( from.data [ last >> 3 ] >> ( 7 - ( last & 7 ) ) & 1 )
			break;

		last--;
	}

	return last > from.at;
}

void media::avc_unescape ( const uint8_t* unit, int32_t size, base::list < uint8_t >& out ) {
	int32_t zeros = 0;

	out.clear ( );
	out.reserve ( size );

	for ( int32_t i = 0; i < size; i++ ) {
		if ( zeros >= 2 && unit [ i ] == 3 ) {
			zeros = 0;

			continue;
		}

		out.push ( unit [ i ] );
		zeros = unit [ i ] == 0 ? zeros + 1 : 0;
	}
}