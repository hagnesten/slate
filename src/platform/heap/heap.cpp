#include "platform/heap/heap.h"
#include "platform/syscalls/syscalls.h"
#include "platform/win32/win32.h"
#include "base/memory/memory.h"

volatile int64_t platform::heap_count = 0;

int64_t platform::heap_live ( ) {
	return heap_count;
}

#if defined ( _WIN32 )

void* platform::heap_take ( size_t bytes ) {
	void* made = HeapAlloc ( GetProcessHeap ( ), 0, bytes );

	if ( made )
		__atomic_add_fetch ( &heap_count, 1, __ATOMIC_SEQ_CST );

	return made;
}

void* platform::heap_resize ( void* block, size_t bytes ) {
	if ( !block )
		return heap_take ( bytes );

	return HeapReAlloc ( GetProcessHeap ( ), 0, block, bytes );
}

void platform::heap_give ( void* block ) {
	HeapFree ( GetProcessHeap ( ), 0, block );
	__atomic_sub_fetch ( &heap_count, 1, __ATOMIC_SEQ_CST );
}

#else

platform::heap_free* platform::heap_lists [ heap_class_count ] = { };

volatile int32_t platform::heap_lock = 0;

void* platform::heap_take ( size_t bytes ) {
	size_t slot = 0;
	size_t size = heap_smallest;

	while ( slot < heap_class_count && size < bytes + sizeof ( heap_head ) ) {
		size <<= 1;
		slot++;
	}

	__atomic_add_fetch ( &heap_count, 1, __ATOMIC_SEQ_CST );

	if ( slot >= heap_class_count ) {
		size_t whole = ( bytes + sizeof ( heap_head ) + 4095 ) & ~static_cast < size_t > ( 4095 );
		long made = system_call ( call_map, 0, static_cast < long > ( whole ), 3, 0x22, -1, 0 );

		if ( made < 0 && made > -4096 )
			return nullptr;

		heap_head* head = reinterpret_cast < heap_head* > ( made );

		head->bytes = whole;
		head->slot = heap_class_count;

		return head + 1;
	}

	while ( __atomic_exchange_n ( &heap_lock, 1, __ATOMIC_ACQUIRE ) ) { }

	if ( !heap_lists [ slot ] ) {
		long made = system_call ( call_map, 0, static_cast < long > ( heap_arena ), 3, 0x22, -1, 0 );

		if ( made < 0 && made > -4096 ) {
			__atomic_store_n ( &heap_lock, 0, __ATOMIC_RELEASE );

			return nullptr;
		}

		uint8_t* arena = reinterpret_cast < uint8_t* > ( made );

		for ( size_t at = 0; at + size <= heap_arena; at += size ) {
			heap_free* piece = reinterpret_cast < heap_free* > ( arena + at );

			piece->next = heap_lists [ slot ];
			heap_lists [ slot ] = piece;
		}
	}

	heap_free* piece = heap_lists [ slot ];

	heap_lists [ slot ] = piece->next;
	__atomic_store_n ( &heap_lock, 0, __ATOMIC_RELEASE );

	heap_head* head = reinterpret_cast < heap_head* > ( piece );

	head->bytes = size;
	head->slot = slot;

	return head + 1;
}

void platform::heap_give ( void* block ) {
	heap_head* head = reinterpret_cast < heap_head* > ( block ) - 1;

	__atomic_sub_fetch ( &heap_count, 1, __ATOMIC_SEQ_CST );

	if ( head->slot >= heap_class_count ) {
		system_call ( call_unmap, reinterpret_cast < long > ( head ), static_cast < long > ( head->bytes ) );

		return;
	}

	size_t slot = head->slot;
	heap_free* piece = reinterpret_cast < heap_free* > ( head );

	while ( __atomic_exchange_n ( &heap_lock, 1, __ATOMIC_ACQUIRE ) ) { }

	piece->next = heap_lists [ slot ];
	heap_lists [ slot ] = piece;
	__atomic_store_n ( &heap_lock, 0, __ATOMIC_RELEASE );
}

void* platform::heap_resize ( void* block, size_t bytes ) {
	if ( !block )
		return heap_take ( bytes );

	heap_head* head = reinterpret_cast < heap_head* > ( block ) - 1;
	size_t held = head->bytes - sizeof ( heap_head );

	if ( bytes <= held )
		return block;

	void* made = heap_take ( bytes );

	if ( made ) {
		base::copy ( made, block, held );
		heap_give ( block );
	}

	return made;
}

#endif