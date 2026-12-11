#include "platform/clock/clock.h"
#include "platform/syscalls/syscalls.h"

#if defined ( _WIN32 )

#include <windows.h>

double platform::seconds_now ( ) {
	LARGE_INTEGER ticks = { };
	LARGE_INTEGER rate = { };

	QueryPerformanceCounter ( &ticks );
	QueryPerformanceFrequency ( &rate );

	return static_cast < double > ( ticks.QuadPart ) / static_cast < double > ( rate.QuadPart ? rate.QuadPart : 1 );
}

void platform::sleep_for ( double seconds ) {
	Sleep ( seconds > 0.0 ? static_cast < DWORD > ( seconds * 1000.0 ) : 0 );
}

#else

double platform::seconds_now ( ) {
	clock_spec now;

	system_call ( call_clock, 1, reinterpret_cast < long > ( &now ) );

	return static_cast < double > ( now.seconds ) + static_cast < double > ( now.nanos ) * 1.0e-9;
}

void platform::sleep_for ( double seconds ) {
	clock_spec wait;

	wait.seconds = static_cast < int64_t > ( seconds );
	wait.nanos = static_cast < int64_t > ( ( seconds - static_cast < double > ( wait.seconds ) ) * 1.0e9 );
	system_call ( call_sleep, reinterpret_cast < long > ( &wait ), 0 );
}

#endif