#include "machine/libraries/libraries.h"

#if defined ( _WIN32 )

#include <windows.h>

void* machine::open_library ( const wchar_t* path ) {

	return path ? LoadLibraryExW ( path, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH ) : nullptr;

}

void* machine::library_symbol ( void* library, const char* name ) {

	return library && name ? reinterpret_cast < void* > ( GetProcAddress ( static_cast < HMODULE > ( library ), name ) ) : nullptr;

}

void machine::close_library ( void* library ) {

	if ( library )
		FreeLibrary ( static_cast < HMODULE > ( library ) );

}

#else

void* machine::open_library ( const wchar_t* ) {

	return nullptr;

}

void* machine::library_symbol ( void*, const char* ) {

	return nullptr;

}

void machine::close_library ( void* ) {

}

#endif