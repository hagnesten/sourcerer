#include "frame/status/status.h"
#include "staple/clock/clock.h"

void frame::status_line::set ( const wchar_t* value ) {

	words.set ( value );
	at = staple::seconds ( );

}

const wchar_t* frame::status_line::get ( ) const {

	return words.get ( );

}

bool frame::status_line::empty ( ) const {

	return words.empty ( ) || alpha ( staple::seconds ( ) ) <= 0.0f;

}

float frame::status_line::alpha ( double now ) const {

	if ( words.empty ( ) )
		return 0.0f;

	double age = now - at;

	if ( age < status_life - status_fade )
		return 1.0f;

	if ( age >= status_life )
		return 0.0f;

	return static_cast < float > ( ( status_life - age ) / status_fade );

}

double frame::status_line::remaining ( double now ) const {

	if ( words.empty ( ) )
		return -1.0;

	double age = now - at;

	if ( age >= status_life )
		return -1.0;

	if ( age < status_life - status_fade )
		return status_life - status_fade - age + 0.01;

	return 0.05;

}