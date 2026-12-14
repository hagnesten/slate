#include "host/clock/clock.h"
#include "host/syscalls/syscalls.h"
#include "host/win32/win32.h"

host::clock_state host::clock_now;

#if defined ( _WIN32 )

double host::seconds_now ( ) {
	int64_t ticks = 0;
	int64_t rate = 0;

	QueryPerformanceCounter ( &ticks );
	QueryPerformanceFrequency ( &rate );

	return static_cast < double > ( ticks ) / static_cast < double > ( rate ? rate : 1 );
}

void host::sleep_for ( double seconds ) {
	if ( !clock_now.tried ) {
		clock_now.tried = true;
		clock_now.timer = CreateWaitableTimerExW ( nullptr, nullptr, 2, 0x1F0003 );
	}

	if ( seconds <= 0.0 ) {
		Sleep ( 0 );

		return;
	}

	int64_t due = -static_cast < int64_t > ( seconds * 1.0e7 );

	if ( clock_now.timer && SetWaitableTimer ( clock_now.timer, &due, 0, nullptr, nullptr, 0 ) ) {
		WaitForSingleObject ( clock_now.timer, 0xFFFFFFFF );

		return;
	}

	Sleep ( static_cast < uint32_t > ( seconds * 1000.0 + 0.5 ) );
}

#else

double host::seconds_now ( ) {
	clock_spec now;

	system_call ( call_clock, 1, reinterpret_cast < long > ( &now ) );

	return static_cast < double > ( now.seconds ) + static_cast < double > ( now.nanos ) * 1.0e-9;
}

void host::sleep_for ( double seconds ) {
	clock_spec wait;

	wait.seconds = static_cast < int64_t > ( seconds );
	wait.nanos = static_cast < int64_t > ( ( seconds - static_cast < double > ( wait.seconds ) ) * 1.0e9 );
	system_call ( call_sleep, reinterpret_cast < long > ( &wait ), 0 );
}

#endif