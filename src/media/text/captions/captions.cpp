#include "media/text/captions/captions.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool media::captions_time ( const char* text, int32_t& at, int32_t end, double& out ) {
	double parts [ 3 ] = { };
	int32_t count = 0;
	double fraction = 0.0;
	double scale = 0.1;
	bool any = false;

	while ( at < end && ( text [ at ] == ' ' || text [ at ] == '\t' ) )
		at++;

	for ( ; at < end && count < 3; at++ ) {
		if ( text [ at ] >= '0' && text [ at ] <= '9' ) {
			parts [ count ] = parts [ count ] * 10.0 + static_cast < double > ( text [ at ] - '0' );
			any = true;
		} else if ( text [ at ] == ':' ) {
			count++;
		} else {
			break;
		}
	}

	if ( at < end && ( text [ at ] == ',' || text [ at ] == '.' ) )
		for ( at++; at < end && text [ at ] >= '0' && text [ at ] <= '9'; at++ ) {
			fraction += static_cast < double > ( text [ at ] - '0' ) * scale;
			scale *= 0.1;
		}

	if ( !any || count < 1 || count > 2 )
		return false;

	out = count == 2 ? parts [ 0 ] * 3600.0 + parts [ 1 ] * 60.0 + parts [ 2 ] + fraction : parts [ 0 ] * 60.0 + parts [ 1 ] + fraction;

	return true;
}

bool media::captions_read ( const uint8_t* data, int64_t size, base::list < cue >& out ) {
	const char* text = reinterpret_cast < const char* > ( data );
	int32_t length = static_cast < int32_t > ( base::least < int64_t > ( size, 0x7FFFFFF0 ) );
	int32_t at = length >= 3 && data [ 0 ] == 0xEF && data [ 1 ] == 0xBB && data [ 2 ] == 0xBF ? 3 : 0;
	cue* open = nullptr;
	base::writer words;

	out.clear ( );

	while ( at <= length ) {
		int32_t end = at;
		int32_t arrow = -1;

		while ( end < length && text [ end ] != '\n' && text [ end ] != '\r' )
			end++;

		for ( int32_t i = at; i + 2 < end; i++ )
			if ( text [ i ] == '-' && text [ i + 1 ] == '-' && text [ i + 2 ] == '>' )
				arrow = i;

		if ( arrow >= 0 ) {
			int32_t first = at;
			int32_t second = arrow + 3;
			double from = 0.0;
			double to = 0.0;

			if ( open )
				open->words = base::text ( words.get ( ) );

			open = nullptr;
			words.clear ( );

			if ( captions_time ( text, first, arrow, from ) && captions_time ( text, second, end, to ) && to > from ) {
				open = &out.emplace ( );
				open->from = from;
				open->to = to;
			}
		} else if ( end == at ) {
			if ( open )
				open->words = base::text ( words.get ( ) );

			open = nullptr;
			words.clear ( );
		} else if ( open ) {
			if ( words.size ( ) > 0 )
				words.add ( "\n" );

			words.add ( text + at, end - at );
		}

		at = end + ( end + 1 < length && text [ end ] == '\r' && text [ end + 1 ] == '\n' ? 2 : 1 );
	}

	if ( open )
		open->words = base::text ( words.get ( ) );

	for ( int32_t i = out.count ( ) - 1; i >= 0; i-- )
		if ( out [ i ].words.empty ( ) )
			out.remove_at ( i );

	return !out.empty ( );
}

void media::captions_stamp ( double seconds, bool web, base::writer& out ) {
	int64_t thousandths = static_cast < int64_t > ( base::most ( seconds, 0.0 ) * 1000.0 + 0.5 );

	out.padded ( static_cast < int32_t > ( thousandths / 3600000 ), 2 ).add ( ":" ).padded ( static_cast < int32_t > ( thousandths / 60000 % 60 ), 2 ).add ( ":" ).padded ( static_cast < int32_t > ( thousandths / 1000 % 60 ), 2 ).add ( web ? "." : "," ).padded ( static_cast < int32_t > ( thousandths % 1000 ), 3 );
}

void media::captions_write ( const base::list < cue >& from, bool web, base::writer& out ) {
	if ( web )
		out.add ( "WEBVTT\n\n" );

	for ( int32_t i = 0; i < from.count ( ); i++ ) {
		if ( !web )
			out.number ( i + 1 ).add ( "\n" );

		captions_stamp ( from [ i ].from, web, out );
		out.add ( " --> " );
		captions_stamp ( from [ i ].to, web, out );
		out.add ( "\n" ).add ( from [ i ].words.get ( ) ).add ( "\n\n" );
	}
}