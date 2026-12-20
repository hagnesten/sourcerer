#include "frame/settings/settings.h"
#include "staple/files/files.h"
#include "staple/utf8/utf8.h"
#include "staple/strings/strings.h"

bool frame::settings_path ( wchar_t* out, int32_t room ) {

	const wchar_t* folder = files::folder ( );
	const wchar_t* tail = L"\\settings.txt";
	int32_t length = 0;

	for ( ; folder [ length ] && length < room - 16; length++ )
		out [ length ] = folder [ length ];

	for ( int32_t i = 0; tail [ i ]; i++ )
		out [ length++ ] = tail [ i ];

	out [ length ] = 0;

	return length > 13;

}

void frame::studio::load_settings ( ) {

	if ( !persist )
		return;

	wchar_t path [ settings_path_room ];
	staple::list < char > data;

	if ( !settings_path ( path, settings_path_room ) || !files::read ( path, data ) )
		return;

	data.push ( 0 );

	const char* cursor = data.data ( );

	while ( *cursor ) {

		const char* line = cursor;

		while ( *cursor && *cursor != '\n' )
			cursor++;

		int32_t length = static_cast < int32_t > ( cursor - line );

		if ( *cursor )
			cursor++;

		while ( length > 0 && ( line [ length - 1 ] == '\r' || line [ length - 1 ] == ' ' ) )
			length--;

		if ( length >= 11 && staple::starts_with ( line, length, "theme light" ) )
			light = true;
		else if ( length >= 10 && staple::starts_with ( line, length, "theme dark" ) )
			light = false;
		else if ( length > 7 && staple::starts_with ( line, length, "recent " ) && recents.count ( ) < recent_room ) {

			wchar_t wide [ 700 ];
			int32_t made = staple::wide_from_utf8 ( line + 7, length - 7, wide, 699 );

			wide [ made > 0 ? made : 0 ] = 0;

			if ( made > 0 )
				recents.push ( staple::text ( wide ) );

		}

	}

}

void frame::studio::save_settings ( ) {

	if ( !persist )
		return;

	wchar_t path [ settings_path_room ];

	if ( !settings_path ( path, settings_path_room ) )
		return;

	staple::list < char > out;
	auto put = [ & ] ( const char* text ) {

		for ( int32_t i = 0; text [ i ]; i++ )
			out.push ( text [ i ] );

	};

	put ( light ? "theme light\n" : "theme dark\n" );

	for ( const staple::text& item : recents ) {

		char narrow [ 2100 ];
		int32_t made = staple::utf8_from_wide ( item.get ( ), item.size ( ), narrow, 2099 );

		if ( made <= 0 )
			continue;

		narrow [ made ] = 0;
		put ( "recent " );
		put ( narrow );
		put ( "\n" );

	}

	files::write ( path, out.data ( ), out.count ( ) );

}