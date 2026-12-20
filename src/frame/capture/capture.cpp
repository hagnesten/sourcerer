#include "frame/capture/capture.h"
#include "browser/core/core.h"
#include "staple/files/files.h"
#include "staple/strings/strings.h"
#include "staple/utf8/utf8.h"
#include "staple/utility/utility.h"

const wchar_t* frame::capture_rest ( link::words& parts ) {

	if ( !parts.cursor )
		return L"";

	while ( *parts.cursor == L' ' || *parts.cursor == L'\t' )
		parts.cursor++;

	return parts.cursor;

}

void frame::capture_frames ( capture_run& run, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ ) {

		run.clock += 1.0 / 60.0;
		run.app->frame ( run.clock );

	}

}

bool frame::capture_shot ( capture_run& run, const wchar_t* path ) {

	run.app->frame ( run.clock );

	bool saved = run.device->save ( run.device->chrome, path, run.app->ink ( link::tone::BASE ), run.app->width, run.app->height );

	run.shots++;

	if ( !saved )
		run.failures++;

	return saved;

}

void frame::capture_click ( capture_run& run, float x, float y, bool twice ) {

	run.app->mouse_move ( math::vec2 ( x, y ) );
	capture_frames ( run, 1 );
	run.app->mouse_button ( true );
	capture_frames ( run, 1 );
	run.app->mouse_button ( false );
	capture_frames ( run, 1 );

	if ( twice ) {

		run.app->mouse_double ( );
		capture_frames ( run, 1 );
		run.app->mouse_button ( false );
		capture_frames ( run, 1 );

	}

}

void frame::capture_line ( capture_run& run, const wchar_t* line ) {

	link::words parts = { line };
	wchar_t word [ 64 ] = { };

	if ( !parts.next ( word, 64 ) || word [ 0 ] == L'#' )
		return;

	if ( staple::same_text ( word, L"size" ) ) {

		int32_t wide = static_cast < int32_t > ( parts.number ( ) );
		int32_t tall = static_cast < int32_t > ( parts.number ( ) );

		run.app->resize ( staple::max ( wide, 320 ), staple::max ( tall, 240 ), 1.0f );
		capture_frames ( run, 2 );

	} else if ( staple::same_text ( word, L"theme" ) ) {

		wchar_t which [ 16 ] = { };

		parts.next ( which, 16 );
		run.app->light = staple::same_text ( which, L"light" );
		run.app->colors = run.app->light ? light_palette ( ) : dark_palette ( );
		capture_frames ( run, 2 );

	} else if ( staple::same_text ( word, L"frames" ) )
		capture_frames ( run, staple::clamp ( static_cast < int32_t > ( parts.number ( ) ), 1, 6000 ) );
	else if ( staple::same_text ( word, L"shot" ) )
		capture_shot ( run, capture_rest ( parts ) );
	else if ( staple::same_text ( word, L"open" ) ) {

		run.app->open_path ( capture_rest ( parts ) );
		capture_frames ( run, 2 );

	} else if ( staple::same_text ( word, L"move" ) ) {

		float x = static_cast < float > ( parts.number ( ) );
		float y = static_cast < float > ( parts.number ( ) );

		run.app->mouse_move ( math::vec2 ( x, y ) );
		capture_frames ( run, 2 );

	} else if ( staple::same_text ( word, L"click" ) || staple::same_text ( word, L"double" ) ) {

		float x = static_cast < float > ( parts.number ( ) );
		float y = static_cast < float > ( parts.number ( ) );

		capture_click ( run, x, y, word [ 0 ] == L'd' );

	} else if ( staple::same_text ( word, L"key" ) ) {

		uint32_t code = static_cast < uint32_t > ( parts.number ( ) );

		run.app->key_down ( code );
		capture_frames ( run, 1 );
		run.app->key_up ( code );
		capture_frames ( run, 1 );

	} else if ( staple::same_text ( word, L"chord" ) ) {

		wchar_t held [ 32 ] = { };

		parts.next ( held, 32 );

		uint32_t code = static_cast < uint32_t > ( parts.number ( ) );

		run.app->modifiers ( staple::contains_folded ( held, L"shift" ), staple::contains_folded ( held, L"ctrl" ), staple::contains_folded ( held, L"alt" ) );
		run.app->key_down ( code );
		capture_frames ( run, 1 );
		run.app->key_up ( code );
		run.app->modifiers ( false, false, false );
		capture_frames ( run, 1 );

	} else if ( staple::same_text ( word, L"wheel" ) ) {

		run.app->wheel ( static_cast < float > ( parts.number ( ) ) );
		capture_frames ( run, 2 );

	} else if ( staple::same_text ( word, L"down" ) || staple::same_text ( word, L"up" ) ) {

		run.app->mouse_button ( word [ 0 ] == L'd' );
		capture_frames ( run, 1 );

	} else if ( staple::same_text ( word, L"hold" ) ) {

		uint32_t code = static_cast < uint32_t > ( parts.number ( ) );
		int32_t frames = staple::clamp ( static_cast < int32_t > ( parts.number ( ) ), 1, 600 );

		run.app->key_down ( code );
		capture_frames ( run, frames );
		run.app->key_up ( code );
		capture_frames ( run, 1 );

	} else if ( staple::same_text ( word, L"type" ) ) {

		for ( const wchar_t* at = capture_rest ( parts ); *at; at++ )
			run.app->typed_char ( *at );

		capture_frames ( run, 2 );

	} else if ( staple::same_text ( word, L"log" ) ) {

		run.app->log_open = !run.app->log_open;
		capture_frames ( run, 2 );

	} else if ( run.app->viewer ) {

		wchar_t rest [ 1024 ] = { };

		staple::copy_text ( capture_rest ( parts ), rest, 1024 );
		run.app->viewer->script ( word, rest );
		capture_frames ( run, 2 );

	}

}

int32_t frame::run_capture ( const wchar_t* script_path, const wchar_t* single_shot ) {

	capture_run run;

	run.device = new optics::gpu ( );
	run.app = new studio ( );
	run.app->persist = false;
	run.app->fixed_step = true;

	if ( !run.device->setup ( ) || !run.app->setup ( run.device ) )
		return 1;

	run.app->light = false;
	run.app->colors = dark_palette ( );
	run.app->resize ( 1600, 900, 1.0f );
	capture_frames ( run, 3 );

	if ( script_path ) {

		staple::list < char > data;

		if ( !files::read ( script_path, data ) )
			return 1;

		data.push ( 0 );

		const char* cursor = data.data ( );

		while ( *cursor ) {

			const char* start = cursor;

			while ( *cursor && *cursor != '\n' )
				cursor++;

			int32_t length = static_cast < int32_t > ( cursor - start );

			if ( *cursor )
				cursor++;

			while ( length > 0 && ( start [ length - 1 ] == '\r' || start [ length - 1 ] == ' ' ) )
				length--;

			wchar_t wide [ 1100 ] = { };
			int32_t made = staple::wide_from_utf8 ( start, length, wide, 1099 );

			wide [ made > 0 ? made : 0 ] = 0;

			if ( made > 0 )
				capture_line ( run, wide );

		}

	}

	if ( single_shot ) {

		capture_frames ( run, 4 );
		capture_shot ( run, single_shot );

	}

	int32_t failures = run.failures;

	run.app->shutdown ( );
	run.device->shutdown ( );
	delete run.app;
	delete run.device;

	return failures;

}