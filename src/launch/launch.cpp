#include "launch/launch.h"
#include "freestanding/startup/startup.h"
#include "frame/window/window.h"
#include "frame/capture/capture.h"
#include "browser/core/core.h"
#include "machine/process/process.h"
#include "machine/desktop/desktop.h"
#include "machine/files/files.h"
#include "staple/list/list.h"
#include "staple/utf8/utf8.h"
#include "staple/strings/strings.h"
#include <windows.h>
#include <objbase.h>

bool launch::has_flag ( const wchar_t* name ) {

	wchar_t** values = nullptr;
	int32_t count = machine::arguments ( values );

	for ( int32_t i = 1; values && i < count; i++ )
		if ( staple::same_text ( values [ i ], name ) )
			return true;

	return false;

}

const wchar_t* launch::first_path ( ) {

	wchar_t** values = nullptr;
	int32_t count = machine::arguments ( values );

	if ( !values || count < 2 || !values [ 1 ] || values [ 1 ] [ 0 ] == L'-' )
		return nullptr;

	return values [ 1 ];

}

void launch::write_out ( const wchar_t* path, const wchar_t* text ) {

	int32_t wide_length = staple::text_length ( text );
	staple::list < char > narrow;

	narrow.resize ( static_cast < size_t > ( wide_length ) * 3 + 4 );

	int32_t length = staple::utf8_from_wide ( text, wide_length, narrow.data ( ), static_cast < int32_t > ( narrow.count ( ) ) - 1 );

	if ( length <= 0 )
		return;

	if ( path ) {

		int64_t handle = machine::open_write ( path );

		if ( handle == machine::no_file )
			return;

		machine::write ( handle, narrow.data ( ), static_cast < uint64_t > ( length ) );
		machine::close ( handle );

		return;

	}

	DWORD written = 0;

	WriteFile ( reinterpret_cast < HANDLE > ( machine::standard_output ( ) ), narrow.data ( ), static_cast < DWORD > ( length ), &written, nullptr );

}

int32_t launch::run_self_test ( ) {

	frame::studio* app = new frame::studio ( );
	staple::list < wchar_t > report;

	report.resize ( 65536 );
	report [ 0 ] = 0;
	app->persist = false;
	app->setup ( nullptr );

	int32_t failures = app->viewer->self_test ( report.data ( ), static_cast < int32_t > ( report.count ( ) ) );

	write_out ( app->argument ( L"--self-test-out" ), report.data ( ) );
	app->shutdown ( );
	delete app;

	return failures;

}

int32_t launch::run_window ( ) {

	frame::desk.device = new optics::gpu ( );
	frame::desk.app = new frame::studio ( );

	if ( !frame::desk.device->setup ( ) || !frame::desk.app->setup ( frame::desk.device ) )
		return 1;

	if ( frame::desk.app->viewer->harness ( ) ) {

		frame::desk.app->shutdown ( );
		frame::desk.device->shutdown ( );

		return 0;

	}

	if ( !frame::open_window ( ) )
		return 1;

	const wchar_t* path = first_path ( );

	if ( path )
		frame::desk.app->open_path ( path );

	int32_t code = frame::run_loop ( );

	frame::desk.app->save_settings ( );
	frame::desk.app->shutdown ( );
	frame::desk.device->release ( frame::desk.target );
	frame::desk.device->shutdown ( );

	return code;

}

int program_main ( ) {

	CoInitializeEx ( nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );

	frame::studio* probe = new frame::studio ( );
	const wchar_t* script = probe->argument ( L"--script-file" );
	const wchar_t* shot = probe->argument ( L"--capture" );
	int32_t code = 0;

	delete probe;

	if ( launch::has_flag ( L"--self-test" ) )
		code = launch::run_self_test ( );
	else if ( script || shot )
		code = frame::run_capture ( script, shot );
	else
		code = launch::run_window ( );

	CoUninitialize ( );

	return code;

}