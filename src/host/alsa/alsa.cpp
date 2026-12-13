#include "host/alsa/alsa.h"
#include "host/syscalls/syscalls.h"
#include "base/writer/writer.h"

#if defined ( __linux__ )

host::alsa_state host::alsa_now;

void host::alsa_fill ( alsa_params& params, int32_t rate ) {
	const uint32_t exact [ 12 ] [ 2 ] = { { 16, 16 }, { 32, 32 }, { 2, 2 }, { 0, 0 }, { 0, ~0u }, { alsa_period, alsa_period }, { 0, ~0u }, { alsa_periods, alsa_periods }, { 0, ~0u }, { 0, ~0u }, { 0, ~0u }, { 0, ~0u } };

	params = alsa_params { };

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t w = 0; w < 8; w++ )
			params.masks [ i ].bits [ w ] = 0;

	params.masks [ 0 ].bits [ 0 ] = 1u << 3;
	params.masks [ 1 ].bits [ 0 ] = 1u << 2;
	params.masks [ 2 ].bits [ 0 ] = 1u;

	for ( int32_t i = 0; i < 12; i++ ) {
		params.intervals [ i ].low = exact [ i ] [ 0 ];
		params.intervals [ i ].high = exact [ i ] [ 1 ];
		params.intervals [ i ].flags = exact [ i ] [ 0 ] == exact [ i ] [ 1 ] ? 4u : 0u;
	}

	params.intervals [ 3 ].low = static_cast < uint32_t > ( rate );
	params.intervals [ 3 ].high = static_cast < uint32_t > ( rate );
	params.intervals [ 3 ].flags = 4u;
}

long host::alsa_device ( int32_t card, int32_t device, bool capture, int32_t rate, int32_t& buffer ) {
	base::writer path;
	alsa_params params;

	path.add ( "/dev/snd/pcmC" ).number ( card ).letter ( 'D' ).number ( device ).letter ( capture ? 'c' : 'p' );

	long file = system_call ( call_open_at, open_at_here, reinterpret_cast < long > ( path.get ( ) ), 2 | 04000 | 02000000, 0 );

	if ( file < 0 )
		return -1;

	alsa_fill ( params, rate );

	if ( system_call ( call_control, file, alsa_set_params, reinterpret_cast < long > ( &params ) ) < 0 || system_call ( call_control, file, alsa_prepare ) < 0 ) {
		system_call ( call_close, file );

		return -1;
	}

	buffer = static_cast < int32_t > ( params.intervals [ 9 ].low );

	return file;
}

bool host::alsa_open ( int32_t rate ) {
	alsa_close ( );

	for ( int32_t card = 0; card < 8; card++ ) {
		int32_t buffer = 0;
		long file = alsa_device ( card, 0, false, rate, buffer );

		if ( file < 0 )
			continue;

		alsa_now.file = file;
		alsa_now.rate = rate;
		alsa_now.buffer = buffer > 0 ? buffer : alsa_period * alsa_periods;
		alsa_now.period = alsa_period;
		alsa_now.broken = false;

		return true;
	}

	return false;
}

int32_t host::alsa_room ( ) {
	int64_t delay = 0;

	if ( alsa_now.file < 0 )
		return 0;

	long fine = system_call ( call_control, alsa_now.file, alsa_delay, reinterpret_cast < long > ( &delay ) );

	if ( fine == -32 ) {
		system_call ( call_control, alsa_now.file, alsa_prepare );

		return alsa_now.buffer;
	}

	if ( fine < 0 )
		return alsa_now.period;

	int64_t room = alsa_now.buffer - delay;

	return static_cast < int32_t > ( room < 0 ? 0 : room );
}

int32_t host::alsa_write ( const int16_t* stereo, int32_t frames ) {
	alsa_transfer move;

	if ( alsa_now.file < 0 || frames <= 0 )
		return 0;

	move.data = const_cast < int16_t* > ( stereo );
	move.frames = static_cast < uint64_t > ( frames );

	long fine = system_call ( call_control, alsa_now.file, alsa_write_frames, reinterpret_cast < long > ( &move ) );

	if ( fine == -32 ) {
		system_call ( call_control, alsa_now.file, alsa_prepare );
		move.result = 0;
		fine = system_call ( call_control, alsa_now.file, alsa_write_frames, reinterpret_cast < long > ( &move ) );
	}

	if ( fine < 0 && fine != -11 ) {
		alsa_now.broken = true;

		return 0;
	}

	return fine < 0 ? 0 : static_cast < int32_t > ( move.result );
}

int32_t host::alsa_read ( long file, int16_t* stereo, int32_t frames ) {
	alsa_transfer move;

	move.data = stereo;
	move.frames = static_cast < uint64_t > ( frames );

	long fine = system_call ( call_control, file, alsa_read_frames, reinterpret_cast < long > ( &move ) );

	if ( fine == -32 ) {
		system_call ( call_control, file, alsa_prepare );

		return 0;
	}

	return fine < 0 ? 0 : static_cast < int32_t > ( move.result );
}

void host::alsa_stop ( ) {
	if ( alsa_now.file < 0 )
		return;

	system_call ( call_control, alsa_now.file, alsa_drop );
	system_call ( call_control, alsa_now.file, alsa_prepare );
}

void host::alsa_close ( ) {
	if ( alsa_now.file >= 0 )
		system_call ( call_close, alsa_now.file );

	alsa_now = alsa_state { };
}

#endif