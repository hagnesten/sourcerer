#include "formats/search/search.h"
#include "formats/resource/resource.h"
#include "formats/source2/source2.h"
#include "formats/panorama/panorama.h"
#include "staple/strings/strings.h"
#include "staple/utf8/utf8.h"
#include "staple/writer/writer.h"
#include "staple/utility/utility.h"

uint32_t formats::content_hash ( const char* text, int32_t length ) {

	uint32_t hash = 2166136261u;

	for ( int32_t i = 0; i < length; i++ )
		hash = ( hash ^ static_cast < uint8_t > ( text [ i ] ) ) * 16777619u;

	return hash;

}

uint32_t formats::content_path_hash ( const wchar_t* path ) {

	uint32_t hash = 2166136261u;

	for ( const wchar_t* at = path; *at; at++ )
		hash = ( hash ^ static_cast < uint32_t > ( staple::fold_case ( *at ) ) ) * 16777619u;

	return hash;

}

void formats::content_map_paths ( const asset_archive& archive, content_index& index ) {

	size_t room = 1024;

	while ( room < static_cast < size_t > ( archive.entries.count ( ) ) * 2 )
		room *= 2;

	index.path_slots.fill ( room, -1 );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		size_t at = content_path_hash ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ) ) & ( room - 1 );

		while ( index.path_slots [ at ] >= 0 )
			at = ( at + 1 ) & ( room - 1 );

		index.path_slots [ at ] = i;

	}

}

int32_t formats::content_find_path ( const asset_archive& archive, const content_index& index, const wchar_t* path ) {

	if ( index.path_slots.empty ( ) )
		return -1;

	size_t mask = index.path_slots.size ( ) - 1;
	size_t at = content_path_hash ( path ) & mask;

	while ( index.path_slots [ at ] >= 0 ) {

		int32_t entry = index.path_slots [ at ];

		if ( !staple::compare_folded ( archive.entries [ static_cast < size_t > ( entry ) ].path.get ( ), path ) )
			return entry;

		at = ( at + 1 ) & mask;

	}

	return -1;

}

int32_t formats::content_find_reference ( const asset_archive& archive, const content_index& index, const wchar_t* name ) {

	int32_t found = content_find_path ( archive, index, staple::writer ( ).add ( name ).add ( L"_c" ).text ( ) );

	return found >= 0 ? found : content_find_path ( archive, index, name );

}

int32_t formats::content_intern ( content_index& index, const char* text, int32_t length ) {

	if ( index.slots.empty ( ) )
		index.slots.fill ( 1u << 16, -1 );

	if ( ( index.starts.size ( ) + 1 ) * 2 > index.slots.size ( ) ) {

		size_t room = index.slots.size ( ) * 2;

		index.slots.fill ( room, -1 );

		for ( int32_t id = 0; id < index.starts.count ( ); id++ ) {

			const char* known = index.pool.data ( ) + index.starts [ static_cast < size_t > ( id ) ];
			size_t at = content_hash ( known, staple::text_length ( known ) ) & ( room - 1 );

			while ( index.slots [ at ] >= 0 )
				at = ( at + 1 ) & ( room - 1 );

			index.slots [ at ] = id;

		}

	}

	size_t mask = index.slots.size ( ) - 1;
	size_t at = content_hash ( text, length ) & mask;

	while ( index.slots [ at ] >= 0 ) {

		int32_t id = index.slots [ at ];
		const char* known = index.pool.data ( ) + index.starts [ static_cast < size_t > ( id ) ];
		bool same = true;

		for ( int32_t i = 0; same && i < length; i++ )
			same = known [ i ] == text [ i ];

		if ( same && !known [ length ] )
			return id;

		at = ( at + 1 ) & mask;

	}

	int32_t made = index.starts.count ( );

	index.starts.push ( static_cast < uint32_t > ( index.pool.size ( ) ) );

	for ( int32_t i = 0; i < length; i++ )
		index.pool.push ( text [ i ] );

	index.pool.push ( 0 );
	index.slots [ at ] = made;

	return made;

}

const char* formats::content_string ( const content_index& index, int32_t id ) {

	return id >= 0 && id < index.starts.count ( ) ? index.pool.data ( ) + index.starts [ static_cast < size_t > ( id ) ] : "";

}

void formats::content_add_line ( content_lines& lines, const wchar_t* text, int32_t length ) {

	while ( length > 0 && ( *text == L' ' || *text == L'\t' ) ) {

		text++;
		length--;

	}

	while ( length > 0 && ( text [ length - 1 ] == L' ' || text [ length - 1 ] == L'\t' || text [ length - 1 ] == L'\r' ) )
		length--;

	if ( length < 2 || lines.starts.count ( ) >= content_file_lines )
		return;

	char narrow [ content_line_limit * 4 + 8 ];
	int32_t made = staple::utf8_from_wide ( text, staple::min ( length, content_line_limit ), narrow, content_line_limit * 4 + 4 );

	if ( made <= 0 )
		return;

	lines.starts.push ( lines.bytes.count ( ) );

	for ( int32_t i = 0; i < made; i++ )
		lines.bytes.push ( narrow [ i ] ? narrow [ i ] : ' ' );

	lines.bytes.push ( 0 );

}

void formats::content_text_lines ( const wchar_t* text, int32_t length, content_lines& lines ) {

	int32_t start = 0;

	for ( int32_t i = 0; i <= length; i++ ) {

		if ( i < length && text [ i ] != L'\n' )
			continue;

		content_add_line ( lines, text + start, i - start );
		start = i + 1;

	}

}

void formats::content_kv3_lines ( const kv3_document& document, int32_t node, const wchar_t* context, int32_t depth, content_lines& lines ) {

	if ( node < 0 || node >= document.nodes.count ( ) || depth > content_kv3_depth )
		return;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( node ) ];

	if ( item.kind != kv3_kind::OBJECT && item.kind != kv3_kind::ARRAY )
		return;

	for ( int32_t i = 0; i < item.count; i++ ) {

		int32_t child = document.links [ static_cast < size_t > ( item.first + i ) ];
		const kv3_node& value = document.nodes [ static_cast < size_t > ( child ) ];
		const wchar_t* key = item.kind == kv3_kind::OBJECT ? kv3_key ( document, child ) : context;

		if ( value.kind == kv3_kind::STRING ) {

			staple::writer line;

			if ( *key )
				line.add ( key ).add ( L" = " );

			line.add ( L"\"" ).add ( kv3_string ( document, child, nullptr ) ).add ( L"\"" );
			content_add_line ( lines, line.text ( ), line.size ( ) );

		} else if ( value.kind == kv3_kind::OBJECT || value.kind == kv3_kind::ARRAY ) {

			if ( item.kind == kv3_kind::OBJECT )
				content_add_line ( lines, key, staple::text_length ( key ) );

			content_kv3_lines ( document, child, key, depth + 1, lines );

		}

	}

}

void formats::content_kv3_paths ( const asset_archive& archive, const content_index& index, const kv3_document& document, int32_t entry, staple::list < int32_t >& refs ) {

	for ( int32_t node = 0; node < document.nodes.count ( ); node++ ) {

		if ( document.nodes [ static_cast < size_t > ( node ) ].kind != kv3_kind::STRING )
			continue;

		const wchar_t* value = kv3_string ( document, node, nullptr );
		int32_t length = staple::text_length ( value );
		bool folder = false;
		bool dot = false;

		if ( length < 5 || length > content_path_limit )
			continue;

		wchar_t path [ content_path_limit + 4 ];

		for ( int32_t i = 0; i <= length; i++ ) {

			path [ i ] = value [ i ] == L'\\' ? L'/' : value [ i ];
			folder = folder || path [ i ] == L'/';
			dot = path [ i ] == L'.' ? true : ( path [ i ] == L'/' ? false : dot );

		}

		if ( !folder || !dot )
			continue;

		int32_t found = content_find_reference ( archive, index, path );
		bool known = found < 0 || found == entry;

		for ( int32_t have : refs )
			known = known || have == found;

		if ( !known )
			refs.push ( found );

	}

}

bool formats::content_other_language ( const wchar_t* path ) {

	for ( const wchar_t* language : content_languages )
		if ( ends_with_folded ( path, language ) )
			return true;

	return false;

}

bool formats::content_wants_text ( const asset_entry& entry ) {

	bool kind = entry.kind == asset_kind::TEXT || entry.kind == asset_kind::MATERIAL || entry.kind == asset_kind::PARTICLE || entry.kind == asset_kind::DATA;

	return kind && !content_other_language ( entry.path.get ( ) );

}

void formats::content_scan ( const asset_archive& archive, const content_index& index, int32_t entry, staple::list < uint8_t >& scratch, content_lines& lines, staple::list < int32_t >& refs, bool& resource ) {

	lines.bytes.clear ( );
	lines.starts.clear ( );
	refs.clear ( );
	resource = false;

	const asset_entry& item = archive.entries [ static_cast < size_t > ( entry ) ];
	const wchar_t* path = item.path.get ( );
	bool text = content_wants_text ( item ) && item.size <= content_text_limit;
	bool compiled = ends_with_folded ( path, L"_c" );

	if ( ( !text && !compiled ) || entry_missing ( archive, item ) )
		return;

	uint64_t size = 0;
	const uint8_t* data = stored_view ( archive, entry, size );

	if ( !data ) {

		if ( !extract_asset ( archive, entry, scratch ) )
			return;

		data = scratch.data ( );
		size = static_cast < uint64_t > ( scratch.count ( ) );

	}

	resource_info info;

	if ( compiled && read_resource ( data, size, info ) ) {

		resource = true;

		for ( const resource_reference& reference : info.references ) {

			int32_t found = content_find_reference ( archive, index, reference.name.get ( ) );
			bool known = found == entry;

			for ( int32_t have : refs )
				known = known || ( have == found && found >= 0 );

			if ( !known )
				refs.push ( found );

		}

	}

	if ( !text )
		return;

	staple::list < wchar_t > wide;
	source_kind kind = source_kind::NONE;
	uint64_t offset = 0;
	uint64_t length = 0;

	if ( resource && panorama_source ( data, size, path, kind, wide ) ) {

		if ( kind != source_kind::VECTOR )
			content_text_lines ( wide.data ( ), wide.count ( ), lines );

		return;

	}

	if ( resource ) {

		kv3_document document;

		if ( find_resource_block ( data, size, "DATA", offset, length ) && length > 0 && parse_kv3 ( data + offset, length, document ) && !document.nodes.empty ( ) ) {

			content_kv3_lines ( document, 0, L"", 0, lines );
			content_kv3_paths ( archive, index, document, entry, refs );

		}

		return;

	}

	append_utf8 ( data, size, wide );
	content_text_lines ( wide.data ( ), wide.count ( ), lines );

}

void formats::content_finish ( content_index& index, staple::list < content_part >& parts, int32_t entries ) {

	index.text_from.clear ( );
	index.text_ids.clear ( );
	index.uses_from.clear ( );
	index.uses.clear ( );
	index.users_from.clear ( );
	index.users.clear ( );
	index.texts = 0;
	index.resources = 0;
	index.unresolved = 0;

	size_t text_total = 0;
	size_t uses_total = 0;

	for ( const content_part& part : parts ) {

		text_total += part.text_ids.size ( );
		uses_total += part.uses.size ( );

	}

	index.text_ids.reserve ( text_total );
	index.uses.reserve ( uses_total );
	index.text_from.reserve ( static_cast < size_t > ( entries ) + 1 );
	index.uses_from.reserve ( static_cast < size_t > ( entries ) + 1 );

	for ( content_part& part : parts ) {

		int32_t text_base = index.text_ids.count ( );
		int32_t uses_base = index.uses.count ( );

		for ( int32_t i = 0; i < part.last - part.first; i++ ) {

			index.text_from.push ( text_base + part.text_from [ static_cast < size_t > ( i ) ] );
			index.uses_from.push ( uses_base + part.uses_from [ static_cast < size_t > ( i ) ] );

		}

		for ( int32_t id : part.text_ids )
			index.text_ids.push ( id );

		for ( int32_t used : part.uses )
			index.uses.push ( used );

		index.texts += part.texts;
		index.resources += part.resources;
		index.unresolved += part.unresolved;
		part = content_part ( );

	}

	index.text_from.push ( index.text_ids.count ( ) );
	index.uses_from.push ( index.uses.count ( ) );
	index.users_from.fill ( static_cast < size_t > ( entries ) + 1, 0 );

	for ( int32_t used : index.uses )
		index.users_from [ static_cast < size_t > ( used ) + 1 ]++;

	for ( int32_t i = 0; i < entries; i++ )
		index.users_from [ static_cast < size_t > ( i ) + 1 ] += index.users_from [ static_cast < size_t > ( i ) ];

	staple::list < int32_t > fill_at = index.users_from;

	index.users.resize ( index.uses.size ( ) );

	for ( int32_t user = 0; user < entries; user++ ) {

		for ( int32_t k = index.uses_from [ static_cast < size_t > ( user ) ]; k < index.uses_from [ static_cast < size_t > ( user ) + 1 ]; k++ ) {

			int32_t used = index.uses [ static_cast < size_t > ( k ) ];

			index.users [ static_cast < size_t > ( fill_at [ static_cast < size_t > ( used ) ]++ ) ] = user;

		}

	}

}

bool formats::content_contains ( const char* text, const char* query, int32_t length ) {

	char first = query [ 0 ] >= 'A' && query [ 0 ] <= 'Z' ? static_cast < char > ( query [ 0 ] + 32 ) : query [ 0 ];

	for ( const char* at = text; *at; at++ ) {

		char c = *at >= 'A' && *at <= 'Z' ? static_cast < char > ( *at + 32 ) : *at;

		if ( c != first )
			continue;

		int32_t k = 1;

		for ( ; k < length && at [ k ]; k++ ) {

			char a = at [ k ] >= 'A' && at [ k ] <= 'Z' ? static_cast < char > ( at [ k ] + 32 ) : at [ k ];
			char b = query [ k ] >= 'A' && query [ k ] <= 'Z' ? static_cast < char > ( query [ k ] + 32 ) : query [ k ];

			if ( a != b )
				break;

		}

		if ( k == length )
			return true;

	}

	return false;

}

void formats::content_search ( const content_index& index, const wchar_t* query, staple::list < int32_t >& hits ) {

	int32_t entries = index.text_from.count ( ) - 1;

	hits.fill ( static_cast < size_t > ( staple::max ( entries, 0 ) ), -1 );

	char narrow [ 1024 ];
	int32_t length = staple::utf8_from_wide ( query, staple::text_length ( query ), narrow, 1020 );

	if ( length <= 0 || entries <= 0 )
		return;

	narrow [ length ] = 0;

	staple::list < uint8_t > matched;

	matched.fill ( index.starts.size ( ), 0 );

	for ( int32_t id = 0; id < index.starts.count ( ); id++ )
		matched [ static_cast < size_t > ( id ) ] = content_contains ( index.pool.data ( ) + index.starts [ static_cast < size_t > ( id ) ], narrow, length ) ? 1 : 0;

	for ( int32_t entry = 0; entry < entries; entry++ ) {

		for ( int32_t k = index.text_from [ static_cast < size_t > ( entry ) ]; k < index.text_from [ static_cast < size_t > ( entry ) + 1 ]; k++ ) {

			int32_t id = index.text_ids [ static_cast < size_t > ( k ) ];

			if ( matched [ static_cast < size_t > ( id ) ] ) {

				hits [ static_cast < size_t > ( entry ) ] = id;

				break;

			}

		}

	}

}

int32_t formats::content_count ( const staple::list < int32_t >& from, int32_t entry ) {

	if ( entry < 0 || entry + 1 >= from.count ( ) )
		return 0;

	return from [ static_cast < size_t > ( entry ) + 1 ] - from [ static_cast < size_t > ( entry ) ];

}

uint64_t formats::content_memory ( const content_index& index ) {

	uint64_t total = index.pool.size ( );

	total += index.starts.size ( ) * 4 + index.slots.size ( ) * 4 + index.path_slots.size ( ) * 4;
	total += ( index.text_from.size ( ) + index.text_ids.size ( ) + index.uses_from.size ( ) + index.uses.size ( ) + index.users_from.size ( ) + index.users.size ( ) ) * 4;

	return total;

}