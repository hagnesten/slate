#include "media/spill/spill.h"

int32_t media::spill_threshold = spill_chunk;

bool media::spill_start ( spill& into, const char* path ) {
	into.base = 0;
	into.on = host::stream_open ( into.out, path );

	return into.on;
}

int64_t media::spill_at ( const spill& from, const base::list < uint8_t >& buffer ) {
	return from.base + buffer.count ( );
}

void media::spill_flush ( spill& into, base::list < uint8_t >& buffer, bool always ) {
	if ( !into.on || buffer.empty ( ) || ( !always && buffer.count ( ) < spill_threshold ) )
		return;

	host::stream_write ( into.out, buffer.data ( ), buffer.count ( ) );
	into.base += buffer.count ( );
	buffer.clear ( );
}

void media::spill_patch ( spill& into, base::list < uint8_t >& buffer, int64_t at, const uint8_t* bytes, int32_t size ) {
	if ( at >= into.base ) {
		for ( int32_t i = 0; i < size && at - into.base + i < buffer.count ( ); i++ )
			buffer [ static_cast < int32_t > ( at - into.base ) + i ] = bytes [ i ];

		return;
	}

	host::stream_patch ( into.out, at, bytes, size );
}

void media::spill_number ( spill& into, base::list < uint8_t >& buffer, int64_t at, uint64_t value, int32_t bytes ) {
	uint8_t packed [ 8 ];

	for ( int32_t i = 0; i < bytes; i++ )
		packed [ i ] = static_cast < uint8_t > ( value >> ( ( bytes - 1 - i ) * 8 ) );

	spill_patch ( into, buffer, at, packed, bytes );
}

bool media::spill_finish ( spill& into, base::list < uint8_t >& buffer ) {
	if ( !into.on )
		return false;

	spill_flush ( into, buffer, true );
	into.on = false;

	return host::stream_close ( into.out );
}