#include "host/coreaudio/coreaudio.h"

#if defined ( __APPLE__ )

host::coreaudio_state host::coreaudio_now;

void host::coreaudio_fill ( void* user, void* queue, audio_buffer* buffer ) {
	int32_t frames = static_cast < int32_t > ( buffer->capacity / 4 );

	base::ring_take ( coreaudio_now.ring, static_cast < int16_t* > ( buffer->data ), frames );
	buffer->size = static_cast < uint32_t > ( frames * 4 );
	AudioQueueEnqueueBuffer ( queue, buffer, 0, nullptr );
}

bool host::coreaudio_open ( int32_t rate ) {
	audio_format format;

	coreaudio_close ( );

	if ( !AudioQueueNewOutput || !AudioQueueAllocateBuffer || !AudioQueueEnqueueBuffer || !AudioQueueStart || !AudioQueueStop || !AudioQueueDispose )
		return false;

	format.rate = static_cast < double > ( rate );
	base::ring_make ( coreaudio_now.ring, rate / 2 );

	if ( AudioQueueNewOutput ( &format, coreaudio_fill, nullptr, nullptr, nullptr, 0, &coreaudio_now.queue ) != 0 || !coreaudio_now.queue ) {
		coreaudio_now.queue = nullptr;

		return false;
	}

	for ( int32_t i = 0; i < coreaudio_buffers; i++ ) {
		if ( AudioQueueAllocateBuffer ( coreaudio_now.queue, coreaudio_buffer_frames * 4, &coreaudio_now.buffers [ i ] ) != 0 ) {
			coreaudio_close ( );

			return false;
		}

		coreaudio_fill ( nullptr, coreaudio_now.queue, coreaudio_now.buffers [ i ] );
	}

	if ( AudioQueueStart ( coreaudio_now.queue, nullptr ) != 0 ) {
		coreaudio_close ( );

		return false;
	}

	coreaudio_now.running = true;

	return true;
}

void host::coreaudio_close ( ) {
	if ( coreaudio_now.queue ) {
		AudioQueueStop ( coreaudio_now.queue, true );
		AudioQueueDispose ( coreaudio_now.queue, true );
	}

	coreaudio_now.queue = nullptr;
	coreaudio_now.running = false;

	for ( int32_t i = 0; i < coreaudio_buffers; i++ )
		coreaudio_now.buffers [ i ] = nullptr;
}

#endif