#include "platform/clock/clock.h"
#include "platform/syscalls/syscalls.h"
#include "platform/win32/win32.h"

#if defined ( _WIN32 )

double platform::seconds_now ( ) {
	int64_t ticks = 0;
	int64_t rate = 0;

	QueryPerformanceCounter ( &ticks );
	QueryPerformanceFrequency ( &rate );

	return static_cast < double > ( ticks ) / static_cast < double > ( rate ? rate : 1 );
}

void platform::sleep_for ( double seconds ) {
	Sleep ( seconds > 0.0 ? static_cast < uint32_t > ( seconds * 1000.0 ) : 0 );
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