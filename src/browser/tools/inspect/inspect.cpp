#include "browser/tools/inspect/inspect.h"
#include "staple/strings/strings.h"

void browser::browser::assets_load_resource ( ) {

	assets_is_resource = formats::read_resource ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), assets_resource );
	assets_block = -1;
	assets_kv3_ready = false;
	assets_kv3 = formats::kv3_document ( );
	assets_kv3_rows.clear ( );
	assets_kv3_depths.clear ( );
	assets_kv3_closed.clear ( );
	assets_kv3_flat.clear ( );
	assets_kv3_lines.clear ( );
	assets_inspect_scroll = scroller ( );

	if ( !assets_is_resource )
		return;

	int32_t chosen = -1;

	for ( int32_t i = 0; i < assets_resource.blocks.count ( ); i++ ) {

		const formats::resource_block& block = assets_resource.blocks [ static_cast < size_t > ( i ) ];

		if ( !formats::block_is_kv3 ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), block ) )
			continue;

		if ( chosen < 0 || ( block.name [ 0 ] == 'D' && block.name [ 1 ] == 'A' && block.name [ 2 ] == 'T' && block.name [ 3 ] == 'A' ) )
			chosen = i;

	}

	assets_pick_block ( chosen >= 0 ? chosen : 0 );

}

void browser::browser::assets_pick_block ( int32_t block ) {

	assets_block = block >= 0 && block < assets_resource.blocks.count ( ) ? block : -1;
	assets_kv3_mark = -1;
	assets_kv3_ready = false;
	assets_kv3 = formats::kv3_document ( );
	assets_inspect_scroll = scroller ( );

	if ( assets_block < 0 )
		return;

	const formats::resource_block& chosen = assets_resource.blocks [ static_cast < size_t > ( assets_block ) ];

	assets_kv3_ready = formats::block_is_kv3 ( assets_bytes.data ( ), static_cast < uint64_t > ( assets_bytes.count ( ) ), chosen ) && formats::parse_kv3 ( assets_bytes.data ( ) + chosen.offset, chosen.size, assets_kv3 );
	assets_kv3_closed.clear ( );

	for ( int32_t i = 0; i < assets_kv3.nodes.count ( ); i++ )
		assets_kv3_closed.push ( 0 );

	for ( int32_t i = 0; assets_kv3_ready && i < assets_kv3.nodes.count ( ); i++ ) {

		const formats::kv3_node& item = assets_kv3.nodes [ static_cast < size_t > ( i ) ];

		if ( item.kind == formats::kv3_kind::ARRAY && item.count > 16 )
			assets_kv3_closed [ static_cast < size_t > ( i ) ] = 1;

	}

	assets_kv3_refresh ( );

}

void browser::browser::assets_kv3_collect ( int32_t node, int32_t depth, int32_t slot ) {

	if ( node < 0 || node >= assets_kv3.nodes.count ( ) || depth > formats::kv3_depth_limit )
		return;

	assets_kv3_rows.push ( node );
	assets_kv3_depths.push ( depth );
	assets_kv3_slots.push ( slot );

	if ( assets_kv3_closed [ static_cast < size_t > ( node ) ] )
		return;

	const formats::kv3_node& item = assets_kv3.nodes [ static_cast < size_t > ( node ) ];

	for ( int32_t i = 0; i < item.count; i++ )
		assets_kv3_collect ( assets_kv3.links [ static_cast < size_t > ( item.first + i ) ], depth + 1, i );

}

void browser::browser::assets_kv3_refresh ( ) {

	assets_kv3_rows.clear ( );
	assets_kv3_depths.clear ( );
	assets_kv3_slots.clear ( );
	assets_kv3_flat.clear ( );
	assets_kv3_lines.clear ( );

	if ( !assets_kv3_ready || assets_kv3.nodes.empty ( ) )
		return;

	const formats::kv3_node& root = assets_kv3.nodes [ 0 ];

	for ( int32_t i = 0; i < root.count; i++ )
		assets_kv3_collect ( assets_kv3.links [ static_cast < size_t > ( root.first + i ) ], 0, i );

	formats::format_kv3 ( assets_kv3, 0, 0, assets_kv3_flat, assets_kv3_text_limit );
	assets_kv3_lines.push ( 0 );

	for ( int32_t i = 0; i < assets_kv3_flat.count ( ); i++ ) {

		if ( assets_kv3_flat [ static_cast < size_t > ( i ) ] == L'\n' ) {

			assets_kv3_flat [ static_cast < size_t > ( i ) ] = 0;

			if ( i + 1 < assets_kv3_flat.count ( ) )
				assets_kv3_lines.push ( i + 1 );

		}

	}

	assets_kv3_flat.push ( 0 );

}

void browser::browser::assets_reveal ( int32_t index ) {

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	bool flat = assets_kind >= 0 || assets_filter.length > 0;

	for ( int32_t i = 0; path [ i ] && !flat; i++ ) {

		if ( path [ i ] != L'/' )
			continue;

		staple::writer folder;
		bool open = false;

		for ( int32_t k = 0; k < i; k++ )
			folder.add ( path [ k ] );

		for ( const staple::text& item : assets_open_folders )
			open = open || staple::same_text ( item.get ( ), folder.text ( ) );

		if ( !open )
			assets_open_folders.push ( staple::text ( folder.text ( ) ) );

	}

	assets_refilter ( );

	for ( int32_t r = 0; r < assets_rows.count ( ); r++ ) {

		if ( assets_rows [ static_cast < size_t > ( r ) ].entry == index ) {

			assets_scroll.target = static_cast < float > ( staple::max ( r - assets_reveal_margin, 0 ) );

			break;

		}

	}

}

void browser::browser::assets_open_reference ( const wchar_t* name ) {

	int32_t found = assets_find_entry ( staple::writer ( ).add ( name ).add ( L"_c" ).text ( ) );

	if ( found < 0 )
		found = assets_find_entry ( name );

	if ( found < 0 ) {

		assets_note.set ( L"That file is not in this archive." );

		return;

	}

	int32_t keep = assets_inspect;

	assets_reveal ( found );
	assets_select ( found );
	assets_inspect = keep == 3 ? 3 : assets_inspect;

}