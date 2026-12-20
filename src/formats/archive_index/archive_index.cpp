#include "formats/archive_index/archive_index.h"
#include "staple/sort/sort.h"
#include "staple/strings/strings.h"

uint64_t formats::path_hash ( const wchar_t* path ) {

	uint64_t hash = 1469598103934665603ull;

	for ( const wchar_t* at = path ? path : L""; *at; at++ ) {

		wchar_t c = *at == L'\\' ? L'/' : *at;

		if ( c >= L'A' && c <= L'Z' )
			c = static_cast < wchar_t > ( c + 32 );

		hash ^= static_cast < uint64_t > ( c );
		hash *= 1099511628211ull;

	}

	return hash >> lookup_entry_bits;

}

void formats::index_archive ( asset_archive& archive ) {

	archive.lookup.clear ( );
	archive.lookup.reserve ( static_cast < size_t > ( archive.entries.count ( ) ) );

	for ( int32_t i = 0; i < archive.entries.count ( ) && static_cast < uint64_t > ( i ) <= lookup_entry_mask; i++ )
		archive.lookup.push ( ( path_hash ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ) ) << lookup_entry_bits ) | static_cast < uint64_t > ( i ) );

	staple::sort ( archive.lookup.data ( ), archive.lookup.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

}

int32_t formats::find_entry ( asset_archive& archive, const wchar_t* path ) {

	if ( !path || !*path || archive.entries.empty ( ) )
		return -1;

	if ( archive.lookup.count ( ) != archive.entries.count ( ) )
		index_archive ( archive );

	uint64_t hash = path_hash ( path );

	for ( int32_t at = staple::lower_bound ( archive.lookup, hash << lookup_entry_bits ); at < archive.lookup.count ( ) && ( archive.lookup [ static_cast < size_t > ( at ) ] >> lookup_entry_bits ) == hash; at++ ) {

		int32_t entry = static_cast < int32_t > ( archive.lookup [ static_cast < size_t > ( at ) ] & lookup_entry_mask );
		const wchar_t* name = archive.entries [ static_cast < size_t > ( entry ) ].path.get ( );
		bool same = true;

		for ( int32_t i = 0; same; i++ ) {

			wchar_t a = name [ i ] == L'\\' ? L'/' : name [ i ];
			wchar_t b = path [ i ] == L'\\' ? L'/' : path [ i ];

			a = a >= L'A' && a <= L'Z' ? static_cast < wchar_t > ( a + 32 ) : a;
			b = b >= L'A' && b <= L'Z' ? static_cast < wchar_t > ( b + 32 ) : b;
			same = a == b;

			if ( !a || !b )
				break;

		}

		if ( same )
			return entry;

	}

	return -1;

}

bool formats::read_entry ( asset_archive& archive, const wchar_t* path, staple::list < uint8_t >& out ) {

	int32_t entry = find_entry ( archive, path );

	return entry >= 0 && extract_asset ( archive, entry, out );

}