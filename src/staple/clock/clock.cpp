#include "staple/clock/clock.h"
#include "machine/clock/clock.h"

double staple::seconds ( ) {

	return static_cast < double > ( machine::counter ( ) ) / static_cast < double > ( machine::counter_rate ( ) );

}

uint64_t staple::ticks ( ) {

	return machine::counter ( );

}

void staple::pause ( int32_t milliseconds ) {

	machine::sleep ( milliseconds );

}