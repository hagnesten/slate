#include "proof/alsa_proof/alsa_proof.h"
#include "host/alsa/alsa.h"
#include "host/speaker/speaker.h"
#include "host/syscalls/syscalls.h"
#include "host/environment/environment.h"
#include "host/clock/clock.h"
#include "host/files/files.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool proof::alsa_plays_through_a_loopback ( ) {
#if defined ( __linux__ )
	char named [ 16 ] = { };

	if ( sizeof ( host::alsa_params ) != 608 || sizeof ( host::alsa_transfer ) != 24 )
		return false;

	if ( !host::environment_read ( "SLATE_ALSA_LOOP", named, 16 ) || named [ 0 ] < '0' || named [ 0 ] > '9' )
		return true;

	int32_t card = named [ 0 ] - '0';
	int32_t buffer = 0;
	long capture = host::alsa_device ( card, 1, true, 48000, buffer );

	if ( capture < 0 )
		return false;

	host::speaker_now.allowed = true;
	host::speaker_now.failed = false;

	bool opened = host::speaker_open ( 48000 ) && host::speaker_now.device == &host::alsa_now;
	int32_t total = 24000;
	base::list < float > sent;
	base::list < int16_t > heard;
	int16_t chunk [ 2048 ];
	int32_t written = 0;
	double until = host::seconds_now ( ) + 4.0;

	sent.resize ( total * 2 );

	for ( int32_t f = 0; f < total; f++ ) {
		sent [ f * 2 ] = static_cast < float > ( f * 37 % 20000 - 10000 ) / 32767.0f;
		sent [ f * 2 + 1 ] = static_cast < float > ( 9000 - f * 11 % 18000 ) / 32767.0f;
	}

	while ( opened && heard.count ( ) < total * 2 && host::seconds_now ( ) < until ) {
		int32_t room = base::least ( host::speaker_room ( ), total - written );

		if ( room > 0 ) {
			host::speaker_write ( sent.data ( ) + written * 2, room );
			written += room;
		}

		int32_t got = host::alsa_read ( capture, chunk, 1024 );

		for ( int32_t i = 0; i < got * 2; i++ )
			heard.push ( chunk [ i ] );

		if ( got == 0 )
			host::sleep_for ( 0.004 );
	}

	host::speaker_close ( );
	host::system_call ( host::call_close, capture );
	host::speaker_now.allowed = false;

	int32_t start = -1;

	for ( int32_t i = 0; i + 1 < heard.count ( ) / 2 && start < 0; i++ )
		if ( base::magnitude ( heard [ i * 2 ] + 10000 ) <= 1 && base::magnitude ( heard [ i * 2 + 1 ] - 9000 ) <= 1 )
			start = i;

	int32_t matched = 0;

	for ( int32_t f = 0; start >= 0 && f < 10000 && start + f < heard.count ( ) / 2; f++ ) {
		int32_t left = f * 37 % 20000 - 10000;
		int32_t right = 9000 - f * 11 % 18000;

		if ( base::magnitude ( heard [ ( start + f ) * 2 ] - left ) <= 1 && base::magnitude ( heard [ ( start + f ) * 2 + 1 ] - right ) <= 1 )
			matched++;
	}

	base::writer said;

	said.add ( "alsa written " ).number ( written ).add ( " heard " ).number ( heard.count ( ) / 2 ).add ( " start " ).number ( start ).add ( " matched " ).number ( matched ).add ( "\n" );
	host::print ( said.get ( ) );

	return opened && matched == 10000;
#else
	return true;
#endif
}