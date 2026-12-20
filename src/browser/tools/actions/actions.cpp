#include "browser/tools/actions/actions.h"
#include "formats/source2/source2.h"
#include "staple/files/files.h"
#include "machine/files/files.h"
#include "staple/strings/strings.h"

void browser::browser::assets_open ( const wchar_t* path ) {

	formats::asset_archive made;
	staple::writer directory;
	int32_t given = staple::text_length ( path );

	if ( given > 8 && staple::ends_with_folded ( path, L".vpk" ) && path [ given - 8 ] == L'_' && staple::is_digit ( path [ given - 7 ] ) && staple::is_digit ( path [ given - 6 ] ) && staple::is_digit ( path [ given - 5 ] ) ) {

		for ( int32_t i = 0; i < given - 8; i++ )
			directory.add ( path [ i ] );

		directory.add ( L"_dir.vpk" );

		if ( machine::exists ( directory.text ( ) ) ) {

			path = directory.text ( );
			set_field_text ( assets_path, path );

		}

	}

	if ( !assets_open_file ( path, made ) )
		return;

	assets_adopt ( made, path, true );

	if ( assets_archive.entries.count ( ) > map_world_scan_limit )
		return;

	for ( int32_t i = 0; i < assets_archive.entries.count ( ); i++ ) {

		bool world = formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), L"/world.vwrld_c" );
		bool bsp = assets_archive.format == formats::archive_format::BSP && formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), L".bsp" );

		if ( !world && !bsp )
			continue;

		assets_reveal ( i );
		assets_select ( i );

		return;

	}

}

bool browser::browser::assets_open_file ( const wchar_t* path, formats::asset_archive& made ) {

	machine::mapping main_map;

	if ( !machine::map_file ( path, false, main_map ) || !main_map.data ) {

		assets_note.set ( L"Could not read that file." );

		return false;

	}

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

	made.maps.push ( main_map );

	if ( !formats::open_archive_view ( main_map.data, main_map.size, leaf, made ) ) {

		formats::release_archive ( made );
		assets_note.set ( L"Sourcerer does not recognize that file as a Source VPK, Unreal pak or IoStore, or a Unity bundle." );

		return false;

	}

	int32_t length = staple::text_length ( path );

	if ( made.format == formats::archive_format::VPK && formats::ends_with_folded ( path, L"_dir.vpk" ) ) {

		for ( int32_t part = 0; part < 1000; part++ ) {

			staple::writer sibling;
			machine::mapping map;

			for ( int32_t i = 0; i < length - 8; i++ )
				sibling.add ( path [ i ] );

			sibling.add ( L"_" );

			if ( part < 100 )
				sibling.add ( L"0" );

			if ( part < 10 )
				sibling.add ( L"0" );

			sibling.number ( part ).add ( L".vpk" );

			formats::data_view& view = made.part_views.emplace ( );

			if ( !machine::exists ( sibling.text ( ) ) )
				continue;

			if ( !machine::map_file ( sibling.text ( ), false, map ) || !map.data )
				continue;

			made.maps.push ( map );
			view.data = map.data;
			view.size = map.size;

		}

	}

	if ( made.format == formats::archive_format::IOSTORE && formats::ends_with_folded ( path, L".utoc" ) ) {

		staple::writer sibling;
		machine::mapping map;

		for ( int32_t i = 0; i < length - 5; i++ )
			sibling.add ( path [ i ] );

		sibling.add ( L".ucas" );

		if ( !machine::map_file ( sibling.text ( ), false, map ) || !map.data ) {

			formats::release_archive ( made );
			assets_note.set ( L"The matching .ucas file is missing next to the .utoc." );

			return false;

		}

		made.maps.push ( map );
		made.part_views.emplace ( );
		formats::data_view& store = made.part_views.emplace ( );

		store.data = map.data;
		store.size = map.size;
		formats::classify_entries ( made );

	}

	return true;

}

void browser::browser::assets_open_nested ( int32_t index ) {

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return;

	formats::asset_archive made;
	const wchar_t* inner = assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( );
	const wchar_t* leaf = inner;
	staple::writer label;

	for ( const wchar_t* at = inner; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	if ( !formats::extract_asset ( assets_archive, index, made.data ) || !formats::open_archive_view ( made.data.data ( ), static_cast < uint64_t > ( made.data.count ( ) ), leaf, made ) ) {

		formats::release_archive ( made );
		assets_note.set ( L"That file is not an archive Sourcerer can open." );

		return;

	}

	label.add ( assets_open_path.get ( ) ).add ( L" > " ).add ( inner );
	assets_adopt ( made, label.text ( ), false );

}

void browser::browser::assets_adopt ( formats::asset_archive& made, const wchar_t* path, bool remember ) {

	for ( int32_t k = 0; k < assets_tabs.count ( ); k++ ) {

		if ( k != assets_tab && !staple::compare_folded ( assets_tabs [ static_cast < size_t > ( k ) ].path.get ( ), path ) ) {

			formats::release_archive ( made );
			assets_switch_tab ( k );
			show_assets ( );

			return;

		}

	}

	if ( assets_tab < 0 ) {

		assets_tabs.emplace ( );
		assets_tab = assets_tabs.count ( ) - 1;

	} else if ( !assets_archive.entries.empty ( ) && staple::compare_folded ( assets_open_path.get ( ), path ) ) {

		assets_stash_tab ( );
		assets_tabs.emplace ( );
		assets_tab = assets_tabs.count ( ) - 1;

	}

	assets_index_stop ( );
	assets_open_path.set ( path );
	formats::release_archive ( assets_archive );
	assets_archive = staple::move ( made );
	assets_catalog = formats::item_catalog ( );
	assets_catalog_tried = false;
	assets_event_foreign_loaded = false;
	assets_pick = -1;
	assets_previewed = -2;
	assets_kind = -1;
	assets_scroll = scroller ( );
	assets_open_folders.clear ( );
	assets_status.clear ( );
	assets_verify_at = -1;
	assets_verify_chunk = -1;
	assets_resort ( );
	assets_index_start ( );
	show_assets ( );

	if ( remember )
		remember_recent ( path );

}

void browser::browser::show_assets ( ) {

	if ( !binary_loaded ( ) )
		assets_alone = true;

	owner->show ( *this );

	redraw ( 2 );

}

void browser::browser::assets_open_picked ( const wchar_t* path ) {

	staple::copy_text ( path, assets_path.text, 256 );
	assets_path.length = staple::text_length ( assets_path.text );
	assets_open ( path );

}

void browser::browser::assets_capture ( const wchar_t* path, int32_t index ) {

	staple::copy_text ( path, assets_path.text, 256 );
	assets_path.length = staple::text_length ( assets_path.text );
	assets_open ( path );
	assets_select ( index );

}

void browser::browser::assets_resort ( ) {

	formats::sort_entries ( assets_archive, assets_sort, assets_order );
	assets_refilter ( );

}

void browser::browser::assets_sort_by ( formats::sort_key key ) {

	assets_sort.descending = assets_sort.key == key ? !assets_sort.descending : false;
	assets_sort.key = key;
	assets_resort ( );

}

bool browser::browser::assets_filter_match ( const wchar_t* path ) const {

	if ( !staple::has_wildcards ( assets_filter.text ) )
		return staple::contains_folded ( path, assets_filter.text );

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	return staple::wildcard_folded ( path, assets_filter.text ) || staple::wildcard_folded ( leaf, assets_filter.text );

}

void browser::browser::assets_refilter ( ) {

	assets_shown.clear ( );
	assets_rows.clear ( );
	assets_filter_revision = assets_filter.revision;

	bool flat = assets_kind >= 0 || assets_filter.length > 0;
	staple::list < staple::text > stack;

	if ( assets_contents && assets_filter.length ) {

		if ( !assets_index_ready ( ) )
			return;

		formats::content_search ( assets_index, assets_filter.text, assets_content_hits );

		for ( int32_t k = 0; k < assets_order.count ( ); k++ ) {

			int32_t index = assets_order [ static_cast < size_t > ( k ) ];
			int32_t hit = index < assets_content_hits.count ( ) ? assets_content_hits [ static_cast < size_t > ( index ) ] : -1;

			if ( hit < 0 || ( assets_kind >= 0 && static_cast < int32_t > ( assets_archive.entries [ static_cast < size_t > ( index ) ].kind ) != assets_kind ) )
				continue;

			asset_row& made = assets_rows.emplace ( );

			assets_shown.push ( index );
			made.entry = index;
			made.line = hit;
			made.label.set ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ) );

		}

		return;

	}

	for ( int32_t k = 0; k < assets_order.count ( ); k++ ) {

		int32_t index = assets_order [ static_cast < size_t > ( k ) ];
		const formats::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( index ) ];

		if ( assets_kind >= 0 && static_cast < int32_t > ( entry.kind ) != assets_kind )
			continue;

		if ( assets_filter.length && !assets_filter_match ( entry.path.get ( ) ) )
			continue;

		assets_shown.push ( index );

		if ( flat ) {

			asset_row& made = assets_rows.emplace ( );

			made.entry = index;
			made.label.set ( entry.path.get ( ) );

			continue;

		}

		const wchar_t* path = entry.path.get ( );
		int32_t length = staple::text_length ( path );
		int32_t depth = 0;
		int32_t start = 0;
		bool visible = true;

		for ( int32_t i = 0; i <= length; i++ ) {

			if ( i < length && path [ i ] != L'/' )
				continue;

			if ( i == length ) {

				if ( visible ) {

					asset_row& made = assets_rows.emplace ( );
					staple::writer name;

					for ( int32_t c = start; c < length; c++ )
						name.add ( path [ c ] );

					made.entry = index;
					made.depth = depth;
					made.label.set ( name.text ( ) );

				}

				break;

			}

			staple::writer folder;

			for ( int32_t c = 0; c < i; c++ )
				folder.add ( path [ c ] );

			bool same = depth < stack.count ( ) && staple::same_text ( stack [ static_cast < size_t > ( depth ) ].get ( ), folder.text ( ) );

			bool open = false;

			for ( const staple::text& item : assets_open_folders )
				open = open || staple::same_text ( item.get ( ), folder.text ( ) );

			if ( !same ) {

				while ( stack.count ( ) > depth )
					stack.remove_at ( static_cast < size_t > ( stack.count ( ) - 1 ) );

				stack.push ( staple::text ( folder.text ( ) ) );

				if ( visible ) {

					asset_row& made = assets_rows.emplace ( );
					staple::writer name;

					for ( int32_t c = start; c < i; c++ )
						name.add ( path [ c ] );

					made.depth = depth;
					made.label.set ( name.text ( ) );
					made.folder.set ( folder.text ( ) );
					made.open = open;

				}

			}

			visible = visible && open;
			depth++;
			start = i + 1;

		}

	}

}

void browser::browser::assets_toggle_folder ( const wchar_t* folder ) {

	for ( int32_t i = 0; i < assets_open_folders.count ( ); i++ ) {

		if ( staple::same_text ( assets_open_folders [ static_cast < size_t > ( i ) ].get ( ), folder ) ) {

			assets_open_folders.remove_at ( static_cast < size_t > ( i ) );
			assets_refilter ( );

			return;

		}

	}

	assets_open_folders.push ( staple::text ( folder ) );
	assets_refilter ( );

}

void browser::browser::assets_select ( int32_t index ) {

	if ( assets_edit_on )
		assets_edit_close ( true );

	assets_pick = index;
	assets_previewed = index;
	assets_bytes.clear ( );
	assets_image = decoders::picture ( );
	assets_has_sound = false;
	assets_lines.clear ( );
	assets_vertices = 0;
	assets_faces = 0;
	assets_text_scroll = scroller ( );
	assets_has_model = false;
	assets_is_map = false;
	assets_map_picked = -1;
	assets_skins.clear ( );
	assets_is_texture = false;
	assets_is_material = false;
	assets_sound_stop ( );
	assets_is_vsnd = false;
	assets_has_pcm = false;
	assets_seek_resume = false;
	assets_is_events = false;
	assets_events_export_at = -1;
	assets_source_goto = -1;
	assets_source_mark = -1;
	assets_kv3_mark = -1;
	assets_has_source = false;
	assets_has_particles = false;
	assets_tex_image = formats::texture_image ( );
	assets_tex_bgra.clear ( );

	if ( index < 0 || index >= assets_archive.entries.count ( ) )
		return;

	if ( !formats::extract_asset ( assets_archive, index, assets_bytes ) ) {

		assets_note.set ( L"That file could not be unpacked (unsupported compression or a missing part)." );

		return;

	}

	const uint8_t* data = assets_bytes.data ( );
	uint64_t size = static_cast < uint64_t > ( assets_bytes.count ( ) );

	assets_problem.set ( L"" );
	assets_load_resource ( );

	if ( assets_inspect == 0 || !assets_is_resource )
		assets_inspect = 0;

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vtex_c" ) || formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vtf" ) ) {

		assets_load_texture_view ( );

		return;

	}

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vmdl_c" ) ) {

		assets_load_model ( index );

		return;

	}

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vwrld_c" ) && assets_load_map ( index ) )
		return;

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".mdl" ) ) {

		assets_load_studio_model ( index );

		return;

	}

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".bsp" ) ) {

		if ( !assets_load_bsp_map ( index ) )
			assets_load_bsp_preview ( index );

		return;

	}

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vpcf_c" ) && assets_load_particles ( index ) )
		return;

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vsnd_c" ) ) {

		assets_load_sound_view ( );

		return;

	}

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vsndevts_c" ) && assets_load_events_view ( ) )
		return;

	if ( formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vmat_c" ) || formats::ends_with_folded ( assets_archive.entries [ static_cast < size_t > ( index ) ].path.get ( ), L".vmt" ) ) {

		assets_load_material_view ( );

		return;

	}

	if ( formats::decode_asset_image ( data, size, assets_image ) ) {

		assets_picture_texture ( assets_image );

		return;

	}

	if ( assets_load_source_view ( index ) )
		return;

	assets_has_sound = formats::read_wav ( data, size, assets_sound );

	if ( !assets_has_sound )
		formats::mesh_wireframe ( data, size, assets_lines, assets_vertices, assets_faces );

}

void browser::browser::assets_export ( bool everything ) {

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	int32_t done = 0;
	int32_t first = everything ? 0 : assets_pick;
	int32_t last = everything ? assets_archive.entries.count ( ) - 1 : assets_pick;

	for ( int32_t i = first; i >= 0 && i <= last && done < assets_export_limit; i++ ) {

		staple::list < uint8_t > bytes;
		staple::writer path;
		const formats::asset_entry& entry = assets_archive.entries [ static_cast < size_t > ( i ) ];

		if ( !formats::extract_asset ( assets_archive, i, bytes ) || bytes.empty ( ) )
			continue;

		path.add ( assets_folder.text ).add ( L"\\" );

		for ( const wchar_t* at = entry.path.get ( ); *at; at++ )
			path.add ( *at == L'/' || *at == L'\\' || *at == L':' ? L'_' : *at );

		if ( files::write ( path.text ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) )
			done++;

	}

	assets_note.set ( done ? staple::writer ( ).add ( L"Exported " ).number ( done ).add ( done == 1 ? L" file." : L" files." ).text ( ) : L"Nothing was exported. Check that the folder exists." );

}

void browser::browser::assets_command ( const wchar_t* rest ) {

	const wchar_t* at = rest;

	while ( *at == L' ' )
		at++;

	const wchar_t* verb = at;

	while ( *at && *at != L' ' )
		at++;

	int32_t verb_length = static_cast < int32_t > ( at - verb );

	while ( *at == L' ' )
		at++;

	if ( verb_length == 4 && staple::starts_with ( verb, 4, L"open" ) && *at ) {

		staple::copy_text ( at, assets_path.text, 256 );
		assets_path.length = staple::text_length ( assets_path.text );
		assets_open ( at );

	} else if ( verb_length == 6 && staple::starts_with ( verb, 6, L"export" ) && *at ) {

		staple::copy_text ( at, assets_folder.text, 256 );
		assets_folder.length = staple::text_length ( assets_folder.text );
		assets_export ( true );

	} else
		log ( link::note::WARN, L"assets open <archive> or assets export <folder>" );

}