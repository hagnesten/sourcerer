#include "machine/desktop/desktop.h"

machine::clipboard_hooks machine::clipboard_link;

#if defined ( _WIN32 )

#include <windows.h>

void machine::set_title ( void* window, const wchar_t* text ) {

	SetWindowTextW ( static_cast < HWND > ( window ), text );

}

bool machine::clipboard_put ( void* window, const wchar_t* text, int32_t length ) {

	if ( !OpenClipboard ( static_cast < HWND > ( window ) ) )
		return false;

	EmptyClipboard ( );

	HGLOBAL block = GlobalAlloc ( GMEM_MOVEABLE, static_cast < size_t > ( length + 1 ) * sizeof ( wchar_t ) );
	bool ok = false;

	if ( block ) {

		wchar_t* target = static_cast < wchar_t* > ( GlobalLock ( block ) );

		for ( int32_t i = 0; i < length; i++ )
			target [ i ] = text [ i ];

		target [ length ] = 0;
		GlobalUnlock ( block );
		ok = SetClipboardData ( CF_UNICODETEXT, block ) != nullptr;

		if ( !ok )
			GlobalFree ( block );

	}

	CloseClipboard ( );

	return ok;

}

bool machine::clipboard_take ( void* window, staple::list < wchar_t >& out ) {

	out.clear ( );

	if ( !IsClipboardFormatAvailable ( CF_UNICODETEXT ) || !OpenClipboard ( static_cast < HWND > ( window ) ) )
		return false;

	HANDLE block = GetClipboardData ( CF_UNICODETEXT );
	const wchar_t* source = block ? static_cast < const wchar_t* > ( GlobalLock ( block ) ) : nullptr;

	if ( source ) {

		for ( int32_t i = 0; source [ i ]; i++ )
			out.push ( source [ i ] );

		GlobalUnlock ( block );

	}

	CloseClipboard ( );
	out.push ( 0 );

	return source != nullptr;

}

bool machine::clipboard_has_text ( ) {

	return IsClipboardFormatAvailable ( CF_UNICODETEXT ) != FALSE;

}

bool machine::key_held ( uint32_t code ) {

	return ( GetKeyState ( static_cast < int > ( code ) ) & 0x8000 ) != 0;

}

void machine::note_key ( uint32_t, bool ) {

}

void machine::wake ( void* window, uint32_t code, uint64_t value ) {

	PostMessageW ( static_cast < HWND > ( window ), WM_APP + code, static_cast < WPARAM > ( value ), 0 );

}

int32_t machine::system_folder ( wchar_t* out, int32_t room, bool wow64 ) {

	UINT length = wow64 ? GetSystemWow64DirectoryW ( out, static_cast < UINT > ( room ) ) : GetSystemDirectoryW ( out, static_cast < UINT > ( room ) );

	return length && length < static_cast < UINT > ( room ) ? static_cast < int32_t > ( length ) : 0;

}

int32_t machine::compare_ordinal ( const wchar_t* a, int32_t a_length, const wchar_t* b, int32_t b_length, bool fold ) {

	return CompareStringOrdinal ( a, a_length, b, b_length, fold ) - CSTR_EQUAL;

}

int64_t machine::standard_input ( ) {

	HANDLE handle = GetStdHandle ( STD_INPUT_HANDLE );

	return handle == INVALID_HANDLE_VALUE || !handle ? -1 : reinterpret_cast < int64_t > ( handle );

}

int64_t machine::standard_output ( ) {

	HANDLE handle = GetStdHandle ( STD_OUTPUT_HANDLE );

	return handle == INVALID_HANDLE_VALUE || !handle ? -1 : reinterpret_cast < int64_t > ( handle );

}

#else

#include "staple/strings/strings.h"

staple::list < wchar_t > machine::clip_text;

uint8_t machine::held_keys [ 256 ];

void machine::set_title ( void*, const wchar_t* ) {

}

bool machine::clipboard_put ( void*, const wchar_t* text, int32_t length ) {

	clip_text.clear ( );

	for ( int32_t i = 0; i < length; i++ )
		clip_text.push ( text [ i ] );

	if ( clipboard_link.claim )
		clipboard_link.claim ( text, length );

	return true;

}

bool machine::clipboard_take ( void*, staple::list < wchar_t >& out ) {

	if ( clipboard_link.fetch && clipboard_link.fetch ( out ) ) {

		while ( !out.empty ( ) && out.back ( ) == 0 )
			out.pop ( );

		bool any = !out.empty ( );

		out.push ( 0 );

		return any;

	}

	out = clip_text;
	out.push ( 0 );

	return clip_text.count ( ) > 0;

}

bool machine::clipboard_has_text ( ) {

	return clip_text.count ( ) > 0 || clipboard_link.fetch != nullptr;

}

bool machine::key_held ( uint32_t code ) {

	return code < 256 && held_keys [ code ];

}

void machine::note_key ( uint32_t code, bool down ) {

	if ( code < 256 )
		held_keys [ code ] = down ? 1 : 0;

}

void machine::wake ( void*, uint32_t, uint64_t ) {

}

int32_t machine::system_folder ( wchar_t*, int32_t, bool ) {

	return 0;

}

int32_t machine::compare_ordinal ( const wchar_t* a, int32_t a_length, const wchar_t* b, int32_t b_length, bool fold ) {

	if ( a_length < 0 )
		a_length = staple::text_length ( a );

	if ( b_length < 0 )
		b_length = staple::text_length ( b );

	for ( int32_t i = 0; i < a_length && i < b_length; i++ ) {

		wchar_t x = fold ? staple::fold_case ( a [ i ] ) : a [ i ];
		wchar_t y = fold ? staple::fold_case ( b [ i ] ) : b [ i ];

		if ( x != y )
			return x < y ? -1 : 1;

	}

	return a_length == b_length ? 0 : ( a_length < b_length ? -1 : 1 );

}

int64_t machine::standard_input ( ) {

	return 0;

}

int64_t machine::standard_output ( ) {

	return 1;

}

#endif