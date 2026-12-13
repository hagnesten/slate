#include "host/speaker/speaker.h"
#include "host/win32_sound/win32_sound.h"
#include "host/pulse/pulse.h"
#include "host/coreaudio/coreaudio.h"
#include "host/alsa/alsa.h"
#include "base/math/math.h"

host::speaker_state host::speaker_now;

#if defined ( _WIN32 )

bool host::speaker_open ( int32_t rate ) {
	wave_format format;

	if ( speaker_now.device )
		return true;

	if ( !speaker_now.allowed || speaker_now.failed )
		return false;

	format.rate = static_cast < uint32_t > ( rate );
	format.bytes_per_second = static_cast < uint32_t > ( rate * 4 );

	if ( waveOutOpen ( &speaker_now.device, wave_any_device, &format, 0, 0, 0 ) != 0 || !speaker_now.device ) {
		speaker_now.device = nullptr;
		speaker_now.failed = true;

		return false;
	}

	speaker_now.rate = rate;
	speaker_now.filling = 0;
	speaker_now.filled = 0;
	speaker_now.samples.clear ( );
	speaker_now.samples.resize ( speaker_blocks * speaker_block_frames * 2 );
	speaker_now.blocks.clear ( );
	speaker_now.blocks.resize ( speaker_blocks * static_cast < int32_t > ( sizeof ( wave_block ) ) );

	for ( int32_t i = 0; i < speaker_blocks; i++ ) {
		wave_block* block = reinterpret_cast < wave_block* > ( speaker_now.blocks.data ( ) ) + i;

		*block = wave_block { };
		block->data = reinterpret_cast < char* > ( speaker_now.samples.data ( ) + i * speaker_block_frames * 2 );
		block->bytes = speaker_block_frames * 4;
		waveOutPrepareHeader ( speaker_now.device, block, sizeof ( wave_block ) );
	}

	return true;
}

int32_t host::speaker_room ( ) {
	int32_t room = 0;

	if ( !speaker_now.device )
		return 0;

	for ( int32_t i = 0; i < speaker_blocks; i++ ) {
		const wave_block* block = reinterpret_cast < const wave_block* > ( speaker_now.blocks.data ( ) ) + i;

		if ( ( block->flags & wave_queued ) == 0 )
			room += speaker_block_frames;
	}

	return base::most ( room - speaker_now.filled, 0 );
}

void host::speaker_write ( const float* stereo, int32_t frames ) {
	if ( !speaker_now.device )
		return;

	for ( int32_t i = 0; i < frames; i++ ) {
		wave_block* block = reinterpret_cast < wave_block* > ( speaker_now.blocks.data ( ) ) + speaker_now.filling;

		if ( ( block->flags & wave_queued ) != 0 )
			return;

		int16_t* out = speaker_now.samples.data ( ) + ( speaker_now.filling * speaker_block_frames + speaker_now.filled ) * 2;

		out [ 0 ] = static_cast < int16_t > ( base::clamp ( stereo [ i * 2 ], -1.0f, 1.0f ) * 32767.0f );
		out [ 1 ] = static_cast < int16_t > ( base::clamp ( stereo [ i * 2 + 1 ], -1.0f, 1.0f ) * 32767.0f );
		speaker_now.filled++;

		if ( speaker_now.filled == speaker_block_frames ) {
			waveOutWrite ( speaker_now.device, block, sizeof ( wave_block ) );
			speaker_now.filling = ( speaker_now.filling + 1 ) % speaker_blocks;
			speaker_now.filled = 0;
		}
	}
}

void host::speaker_stop ( ) {
	if ( !speaker_now.device )
		return;

	waveOutReset ( speaker_now.device );
	speaker_now.filled = 0;
}

void host::speaker_close ( ) {
	if ( !speaker_now.device )
		return;

	waveOutReset ( speaker_now.device );

	for ( int32_t i = 0; i < speaker_blocks; i++ )
		waveOutUnprepareHeader ( speaker_now.device, reinterpret_cast < wave_block* > ( speaker_now.blocks.data ( ) ) + i, sizeof ( wave_block ) );

	waveOutClose ( speaker_now.device );
	speaker_now.device = nullptr;
}

#elif defined ( __APPLE__ )

bool host::speaker_open ( int32_t rate ) {
	if ( speaker_now.device && speaker_now.rate == rate )
		return true;

	if ( speaker_now.device )
		speaker_close ( );

	if ( !speaker_now.allowed || speaker_now.failed )
		return false;

	if ( !coreaudio_open ( rate ) ) {
		speaker_now.failed = true;

		return false;
	}

	speaker_now.device = &coreaudio_now;
	speaker_now.rate = rate;

	return true;
}

int32_t host::speaker_room ( ) {
	return speaker_now.device ? base::ring_room ( coreaudio_now.ring ) : 0;
}

void host::speaker_write ( const float* stereo, int32_t frames ) {
	if ( !speaker_now.device || frames <= 0 )
		return;

	speaker_now.samples.resize ( frames * 2 );

	for ( int32_t i = 0; i < frames * 2; i++ )
		speaker_now.samples [ i ] = static_cast < int16_t > ( base::clamp ( stereo [ i ], -1.0f, 1.0f ) * 32767.0f );

	base::ring_put ( coreaudio_now.ring, speaker_now.samples.data ( ), frames );
}

void host::speaker_stop ( ) {
	if ( speaker_now.device )
		base::ring_drop ( coreaudio_now.ring );
}

void host::speaker_close ( ) {
	if ( !speaker_now.device )
		return;

	coreaudio_close ( );
	speaker_now.device = nullptr;
}

#else

bool host::speaker_open ( int32_t rate ) {
	bool broken = speaker_now.device == &alsa_now ? alsa_now.broken : pulse_now.broken;

	if ( speaker_now.device && !broken && speaker_now.rate == rate )
		return true;

	if ( speaker_now.device )
		speaker_close ( );

	if ( !speaker_now.allowed || speaker_now.failed )
		return false;

	if ( pulse_open ( rate ) )
		speaker_now.device = &pulse_now;
	else if ( alsa_open ( rate ) )
		speaker_now.device = &alsa_now;
	else {
		speaker_now.failed = true;

		return false;
	}

	speaker_now.rate = rate;

	return true;
}

int32_t host::speaker_room ( ) {
	if ( !speaker_now.device )
		return 0;

	if ( speaker_now.device == &alsa_now ) {
		if ( alsa_now.broken ) {
			speaker_close ( );

			return 0;
		}

		return alsa_room ( );
	}

	pulse_pump ( );

	if ( pulse_now.broken ) {
		speaker_close ( );

		return 0;
	}

	return static_cast < int32_t > ( base::most ( pulse_now.wanted / 4, static_cast < int64_t > ( 0 ) ) );
}

void host::speaker_write ( const float* stereo, int32_t frames ) {
	if ( !speaker_now.device || frames <= 0 )
		return;

	speaker_now.samples.resize ( frames * 2 );

	for ( int32_t i = 0; i < frames * 2; i++ )
		speaker_now.samples [ i ] = static_cast < int16_t > ( base::clamp ( stereo [ i ], -1.0f, 1.0f ) * 32767.0f );

	if ( speaker_now.device == &alsa_now )
		alsa_write ( speaker_now.samples.data ( ), frames );
	else
		pulse_write ( speaker_now.samples.data ( ), frames );
}

void host::speaker_stop ( ) {
	if ( speaker_now.device == &alsa_now )
		alsa_stop ( );
	else if ( speaker_now.device )
		pulse_flush ( );
}

void host::speaker_close ( ) {
	if ( !speaker_now.device )
		return;

	if ( speaker_now.device == &alsa_now )
		alsa_close ( );
	else
		pulse_close ( );

	speaker_now.device = nullptr;
}

#endif