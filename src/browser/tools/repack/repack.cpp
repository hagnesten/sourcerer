#include "browser/tools/repack/repack.h"
#include "formats/vpk_writer/vpk_writer.h"
#include "staple/strings/strings.h"

void browser::archive_stem ( const wchar_t* path, staple::writer& out ) {

	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'\\' || *at == L'/' || *at == L'>' ? at + 1 : leaf;

	while ( *leaf == L' ' )
		leaf++;

	int32_t length = staple::text_length ( leaf );

	if ( formats::ends_with_folded ( leaf, L"_dir.vpk" ) )
		length -= 8;
	else {

		for ( int32_t i = length - 1; i > 0; i-- ) {

			if ( leaf [ i ] == L'.' ) {

				length = i;

				break;

			}

		}

	}

	for ( int32_t i = 0; i < length; i++ )
		out.add ( leaf [ i ] == L' ' ? L'_' : leaf [ i ] );

	if ( !out.size ( ) )
		out.add ( L"archive" );

}

void browser::browser::assets_drop_written ( const wchar_t* base ) {

	const wchar_t* endings [ 2 ] = { L".vpk", L"_dir.vpk" };

	for ( int32_t e = 0; e < 2; e++ ) {

		staple::writer path;

		path.add ( base ).add ( endings [ e ] );

		for ( int32_t k = assets_tabs.count ( ) - 1; k >= 0; k-- ) {

			if ( k != assets_tab && !staple::compare_folded ( assets_tabs [ static_cast < size_t > ( k ) ].path.get ( ), path.text ( ) ) )
				assets_close_tab ( k );

		}

	}

}

void browser::browser::assets_repack ( ) {

	staple::list < uint8_t > current;

	if ( assets_edit_on && !assets_edit_commit ( current ) )
		return;

	if ( !assets_folder.length ) {

		assets_note.set ( L"Type the folder to export into first." );

		return;

	}

	staple::list < formats::vpk_input > inputs;
	uint64_t total = 0;
	int32_t edited = 0;

	for ( const formats::asset_entry& entry : assets_archive.entries )
		total += entry.size;

	bool whole = assets_archive.entries.count ( ) <= repack_whole_files && total <= repack_whole_bytes;

	for ( int32_t i = 0; whole && i < assets_archive.entries.count ( ); i++ ) {

		formats::vpk_input& item = inputs.emplace ( );

		item.path = assets_archive.entries [ static_cast < size_t > ( i ) ].path;
		item.archive = &assets_archive;
		item.entry = i;

	}

	for ( const edited_file& file : assets_edits ) {

		if ( !staple::same_text ( file.archive.get ( ), assets_open_path.get ( ) ) )
			continue;

		formats::vpk_input& item = inputs.emplace ( );

		item.path = file.path;
		item.bytes = file.bytes;
		edited++;

	}

	if ( !edited ) {

		assets_note.set ( L"Nothing is edited yet. Change a file in the editor first." );

		return;

	}

	staple::writer stem;
	staple::writer base;
	formats::vpk_options options;
	formats::vpk_report report;
	uint64_t main_size = 0;
	const uint8_t* main = formats::main_bytes ( assets_archive, main_size );

	archive_stem ( assets_open_path.get ( ), stem );
	base.add ( assets_folder.text );

	if ( base.size ( ) && base.text ( ) [ base.size ( ) - 1 ] != L'\\' && base.text ( ) [ base.size ( ) - 1 ] != L'/' )
		base.add ( L"\\" );

	base.add ( stem.text ( ) ).add ( whole ? L"_edited" : L"_override" );
	options.version = assets_archive.format == formats::archive_format::VPK && main && main_size >= 8 && formats::read_u32 ( main + 4 ) == 1 ? 1 : 2;
	options.split = whole && total > formats::vpk_part_limit;
	assets_drop_written ( base.text ( ) );

	if ( !formats::write_vpk ( inputs, base.text ( ), options, report ) ) {

		assets_note.set ( report.problem.get ( ) );

		return;

	}

	if ( assets_edit_on )
		assets_edit_close ( false );

	staple::text written = report.main_path;
	int32_t entries = assets_archive.entries.count ( );

	set_field_text ( assets_path, written.get ( ) );
	assets_open ( written.get ( ) );

	staple::writer note;
	const wchar_t* leaf = written.get ( );

	for ( const wchar_t* at = written.get ( ); *at; at++ )
		leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

	if ( whole )
		note.add ( L"Repacked " ).grouped ( static_cast < uint64_t > ( report.files ) ).add ( L" files with " ).number ( edited ).add ( edited == 1 ? L" edit into " : L" edits into " ).add ( leaf );
	else
		note.add ( stem.text ( ) ).add ( L" has " ).grouped ( static_cast < uint64_t > ( entries ) ).add ( L" files, so " ).add ( leaf ).add ( L" holds only the " ).number ( edited ).add ( edited == 1 ? L" edited file, like a game mod" : L" edited files, like a game mod" );

	assets_note.set ( note.text ( ) );

}