#include "browser/tools/pack/pack.h"
#include "formats/vpk_writer/vpk_writer.h"
#include "machine/files/files.h"
#include "staple/strings/strings.h"

void browser::browser::assets_pack_folder ( ) {

	staple::writer root;
	int32_t length = assets_pack_path.length;

	while ( length > 0 && ( assets_pack_path.text [ length - 1 ] == L'\\' || assets_pack_path.text [ length - 1 ] == L'/' || assets_pack_path.text [ length - 1 ] == L' ' ) )
		length--;

	for ( int32_t i = 0; i < length; i++ )
		root.add ( assets_pack_path.text [ i ] );

	if ( !root.size ( ) ) {

		assets_note.set ( L"Type or browse to the folder to pack first." );

		return;

	}

	if ( root.size ( ) < 4 || !machine::is_folder ( root.text ( ) ) ) {

		assets_note.set ( L"That folder does not exist, or it is a whole drive." );

		return;

	}

	staple::list < formats::vpk_input > inputs;
	uint64_t total = 0;

	formats::vpk_walk_folder ( root.text ( ), L"", 0, inputs );

	if ( inputs.empty ( ) ) {

		assets_note.set ( L"That folder has no files to pack." );

		return;

	}

	for ( const formats::vpk_input& item : inputs )
		total += formats::vpk_input_size ( item );

	formats::vpk_options options;
	formats::vpk_report report;

	options.version = assets_pack_version;
	options.split = total > formats::vpk_part_limit;
	assets_drop_written ( root.text ( ) );

	for ( int32_t e = 0; e < 2 && assets_tab >= 0; e++ ) {

		staple::writer target;

		target.add ( root.text ( ) ).add ( e ? L"_dir.vpk" : L".vpk" );

		if ( !staple::compare_folded ( assets_open_path.get ( ), target.text ( ) ) )
			assets_close_tab ( assets_tab );

	}

	if ( !formats::write_vpk ( inputs, root.text ( ), options, report ) ) {

		assets_note.set ( report.problem.get ( ) );

		return;

	}

	staple::text written = report.main_path;

	set_field_text ( assets_path, written.get ( ) );
	assets_open ( written.get ( ) );

	staple::writer note;
	const wchar_t* leaf = written.get ( );

	for ( const wchar_t* at = written.get ( ); *at; at++ )
		leaf = *at == L'\\' || *at == L'/' ? at + 1 : leaf;

	note.add ( L"Packed " ).grouped ( static_cast < uint64_t > ( report.files ) ).add ( report.files == 1 ? L" file into " : L" files into " ).add ( leaf ).add ( L", VPK v" ).number ( options.version );

	if ( report.parts )
		note.add ( L" with " ).number ( report.parts ).add ( report.parts == 1 ? L" data part" : L" data parts" );

	assets_note.set ( note.text ( ) );

}