#include "machine/clock/clock.h"

#if defined ( _WIN32 )

#include <windows.h>

uint64_t machine::counter ( ) {

	LARGE_INTEGER now;

	QueryPerformanceCounter ( &now );

	return static_cast < uint64_t > ( now.QuadPart );

}

uint64_t machine::counter_rate ( ) {

	static uint64_t rate = 0;

	if ( !rate ) {

		LARGE_INTEGER value;

		QueryPerformanceFrequency ( &value );
		rate = static_cast < uint64_t > ( value.QuadPart );

	}

	return rate;

}

void machine::sleep ( int32_t milliseconds ) {

	Sleep ( static_cast < DWORD > ( milliseconds ) );

}

#elif defined ( __linux__ )

#include "machine/syscalls/syscalls.h"

uint64_t machine::counter ( ) {

	kernel::time_value now = { };

	kernel::call ( kernel::CLOCK, 1, reinterpret_cast < long > ( &now ) );

	return static_cast < uint64_t > ( now.seconds ) * 1000000000ull + static_cast < uint64_t > ( now.nanoseconds );

}

uint64_t machine::counter_rate ( ) {

	return 1000000000ull;

}

void machine::sleep ( int32_t milliseconds ) {

	kernel::time_value span = { milliseconds / 1000, static_cast < int64_t > ( milliseconds % 1000 ) * 1000000 };

	kernel::call ( kernel::NANOSLEEP, reinterpret_cast < long > ( &span ), 0 );

}

#endif