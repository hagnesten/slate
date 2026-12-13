#include "base/ring/ring.h"

void base::ring_make ( sound_ring& ring, int32_t frames ) {
	ring.samples.clear ( );
	ring.samples.resize ( frames * 2 );

	for ( int32_t i = 0; i < frames * 2; i++ )
		ring.samples [ i ] = 0;

	ring.frames = frames;
	__atomic_store_n ( &ring.written, 0, __ATOMIC_SEQ_CST );
	__atomic_store_n ( &ring.read, 0, __ATOMIC_SEQ_CST );
}

int32_t base::ring_room ( const sound_ring& ring ) {
	int64_t used = __atomic_load_n ( &ring.written, __ATOMIC_ACQUIRE ) - __atomic_load_n ( &ring.read, __ATOMIC_ACQUIRE );

	return ring.frames - static_cast < int32_t > ( used );
}

int32_t base::ring_put ( sound_ring& ring, const int16_t* stereo, int32_t frames ) {
	int64_t at = __atomic_load_n ( &ring.written, __ATOMIC_ACQUIRE );
	int32_t fits = ring_room ( ring );
	int32_t count = frames < fits ? frames : fits;

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t slot = static_cast < int32_t > ( ( at + i ) % ring.frames );

		ring.samples [ slot * 2 ] = stereo [ i * 2 ];
		ring.samples [ slot * 2 + 1 ] = stereo [ i * 2 + 1 ];
	}

	__atomic_store_n ( &ring.written, at + count, __ATOMIC_RELEASE );

	return count;
}

int32_t base::ring_take ( sound_ring& ring, int16_t* stereo, int32_t frames ) {
	int64_t at = __atomic_load_n ( &ring.read, __ATOMIC_ACQUIRE );
	int64_t ready = __atomic_load_n ( &ring.written, __ATOMIC_ACQUIRE ) - at;
	int32_t count = static_cast < int32_t > ( ready < frames ? ready : frames );

	for ( int32_t i = 0; i < count; i++ ) {
		int32_t slot = static_cast < int32_t > ( ( at + i ) % ring.frames );

		stereo [ i * 2 ] = ring.samples [ slot * 2 ];
		stereo [ i * 2 + 1 ] = ring.samples [ slot * 2 + 1 ];
	}

	for ( int32_t i = count; i < frames; i++ ) {
		stereo [ i * 2 ] = 0;
		stereo [ i * 2 + 1 ] = 0;
	}

	__atomic_store_n ( &ring.read, at + count, __ATOMIC_RELEASE );

	return count;
}

void base::ring_drop ( sound_ring& ring ) {
	__atomic_store_n ( &ring.read, __atomic_load_n ( &ring.written, __ATOMIC_ACQUIRE ), __ATOMIC_RELEASE );
}