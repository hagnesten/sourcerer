#include "browser/tools/mount/mount.h"
#include "formats/archive_index/archive_index.h"
#include "staple/strings/strings.h"
#include "staple/writer/writer.h"

bool browser::browser::assets_mount ( const wchar_t* path ) {

	if ( !path || !*path )
		return false;

	if ( assets_archive.entries.empty ( ) || assets_archive.format != formats::archive_format::VPK ) {

		assets_note.set ( L"Open a game VPK first, such as pak01_dir.vpk, then mount another VPK on top of it." );
		redraw ( 2 );

		return false;

	}

	if ( assets_archive.mounts.count ( ) >= mount_limit ) {

		assets_note.set ( L"This archive already has as many mounted VPKs as Sourcerer keeps." );
		redraw ( 2 );

		return false;

	}

	for ( const staple::text& mounted : assets_archive.mounts ) {

		if ( !staple::compare_folded ( mounted.get ( ), path ) ) {

			assets_note.set ( L"That VPK is already mounted on this archive." );
			redraw ( 2 );

			return false;

		}

	}

	formats::asset_archive extra;

	if ( !assets_open_file ( path, extra ) )
		return false;

	if ( extra.format != formats::archive_format::VPK || extra.entries.empty ( ) ) {

		formats::release_archive ( extra );
		assets_note.set ( L"Only a Source VPK with files in it can be mounted on top of the open archive." );
		redraw ( 2 );

		return false;

	}

	assets_index_stop ( );
	formats::index_archive ( assets_archive );

	staple::list < int32_t > existing;

	for ( const formats::asset_entry& entry : extra.entries )
		existing.push ( formats::find_entry ( assets_archive, entry.path.get ( ) ) );

	int32_t base = assets_archive.part_views.count ( );

	assets_archive.part_views.push ( extra.main_view );

	for ( const formats::data_view& view : extra.part_views )
		assets_archive.part_views.push ( view );

	for ( const machine::mapping& map : extra.maps )
		assets_archive.maps.push ( map );

	extra.maps.clear ( );
	extra.part_views.clear ( );

	int32_t added = 0;
	int32_t replaced = 0;

	for ( int32_t i = 0; i < extra.entries.count ( ); i++ ) {

		formats::asset_entry made = extra.entries [ static_cast < size_t > ( i ) ];
		int32_t found = existing [ static_cast < size_t > ( i ) ];

		made.part = made.part < 0 ? base : base + 1 + made.part;

		if ( found >= 0 ) {

			made.path = assets_archive.entries [ static_cast < size_t > ( found ) ].path;
			assets_archive.entries [ static_cast < size_t > ( found ) ] = staple::move ( made );
			replaced++;

		} else {

			assets_archive.entries.push ( staple::move ( made ) );
			added++;

		}

	}

	formats::release_archive ( extra );
	formats::index_archive ( assets_archive );
	assets_archive.mounts.push ( staple::text ( path ) );
	assets_archive.mount_parts.push ( base );
	assets_archive.mount_parts.push ( assets_archive.part_views.count ( ) );
	assets_hold_collected = false;
	assets_previewed = -2;
	assets_resort ( );
	assets_index_start ( );

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

	staple::writer note;

	note.add ( L"Mounted " ).add ( leaf ).add ( L" on top: " ).number ( added ).add ( added == 1 ? L" file added" : L" files added" );

	if ( replaced )
		note.add ( L", " ).number ( replaced ).add ( replaced == 1 ? L" game file replaced" : L" game files replaced" );

	note.add ( L". It stays mounted until this archive is closed." );
	assets_note.set ( note.text ( ) );
	show_assets ( );

	return true;

}