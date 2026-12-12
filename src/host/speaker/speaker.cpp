#include "host/speaker/speaker.h"
#include "host/win32_sound/win32_sound.h"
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

#else

bool host::speaker_open ( int32_t rate ) {
	speaker_now.failed = true;

	return false;
}

int32_t host::speaker_room ( ) {
	return 0;
}

void host::speaker_write ( const float* stereo, int32_t frames ) {
}

void host::speaker_stop ( ) {
}

void host::speaker_close ( ) {
}

#endif