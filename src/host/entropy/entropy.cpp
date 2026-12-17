#include "host/entropy/entropy.h"
#include "host/syscalls/syscalls.h"
#include "host/win32/win32.h"

#if defined ( _WIN32 )

bool host::random_bytes ( uint8_t* out, int32_t size ) {
	void* module = LoadLibraryW ( L"advapi32.dll" );

	if ( !module )
		return false;

	uint8_t ( *generate ) ( void*, uint32_t ) = reinterpret_cast < uint8_t ( * ) ( void*, uint32_t ) > ( GetProcAddress ( module, "SystemFunction036" ) );
	bool done = generate && generate ( out, static_cast < uint32_t > ( size ) ) != 0;

	FreeLibrary ( module );

	return done;
}

#else

bool host::random_bytes ( uint8_t* out, int32_t size ) {
	int32_t done = 0;

	while ( done < size ) {
		long got = system_call ( call_random, reinterpret_cast < long > ( out + done ), size - done, 0 );

		if ( got <= 0 )
			return false;

		done += static_cast < int32_t > ( got );
	}

	return true;
}

#endif