#include "browser/tools/kiln/kiln.h"
#include "formats/reference_copy/reference_copy.h"
#include "machine/files/files.h"
#include "machine/process/process.h"
#include "staple/files/files.h"
#include "staple/strings/strings.h"

bool browser::kiln_default_path ( staple::writer& out ) {

	wchar_t profile [ kiln_path_room ] = { };

	out.clear ( );

	if ( machine::environment ( L"USERPROFILE", profile, kiln_path_room ) <= 0 )
		return false;

	out.add ( profile ).add ( kiln_default_tail );

	return true;

}

bool browser::browser::assets_kiln_file ( staple::writer& out ) const {

	wchar_t folder [ kiln_path_room ] = { };

	if ( !owner || owner->argument ( L"--capture" ) || owner->argument ( L"--self-test" ) || owner->argument ( L"--script-file" ) || !machine::settings_folder ( folder, kiln_path_room ) )
		return false;

	out.add ( folder ).add ( machine::path_separator ( ) ).add ( L"vpk-kiln.txt" );

	return true;

}

void browser::browser::assets_kiln_setup ( ) {

	if ( assets_kiln_loaded )
		return;

	staple::writer path;
	staple::list < char > text;

	assets_kiln_loaded = true;

	if ( assets_kiln_file ( path ) && files::read_limited ( path.text ( ), text, kiln_path_room ) && text.count ( ) > 1 ) {

		staple::writer value;

		for ( int32_t i = 0; i + 1 < text.count ( ) && text [ static_cast < size_t > ( i ) ] != '\r' && text [ static_cast < size_t > ( i ) ] != '\n'; i++ )
			value.add ( static_cast < wchar_t > ( static_cast < uint8_t > ( text [ static_cast < size_t > ( i ) ] ) ) );

		set_field_text ( assets_kiln_path, value.text ( ) );

	}

	assets_kiln_revision = assets_kiln_path.revision;

}

void browser::browser::assets_kiln_save ( ) {

	if ( assets_kiln_path.revision == assets_kiln_revision || focused ( assets_kiln_path ) )
		return;

	staple::writer path;
	staple::list < char > bytes;

	assets_kiln_revision = assets_kiln_path.revision;

	if ( !assets_kiln_file ( path ) )
		return;

	for ( int32_t i = 0; i < assets_kiln_path.length; i++ )
		bytes.push ( static_cast < char > ( assets_kiln_path.text [ i ] < 128 ? assets_kiln_path.text [ i ] : '?' ) );

	files::write ( path.text ( ), bytes.data ( ), bytes.count ( ) );

}

bool browser::browser::assets_kiln_target ( ) const {

	if ( assets_pick < 0 || assets_pick >= assets_archive.entries.count ( ) )
		return false;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );

	return formats::ends_with_folded ( path, L".vmdl_c" ) || formats::ends_with_folded ( path, L".vpcf_c" );

}

bool browser::browser::assets_kiln_extract ( staple::writer& main_file, int32_t& count ) {

	wchar_t temp [ kiln_path_room ] = { };
	staple::writer folder;
	staple::list < formats::copied_file > copied;

	main_file.clear ( );
	count = 0;

	if ( !assets_kiln_target ( ) || machine::environment ( L"TEMP", temp, kiln_path_room ) <= 0 )
		return false;

	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );
	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	folder.add ( temp ).add ( L"\\sourcerer-kiln" );
	machine::make_folder ( folder.text ( ) );
	folder.add ( L"\\" );

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		folder.add ( *at );

	machine::make_folder ( folder.text ( ) );

	int32_t depth = !assets_open_path.empty ( ) && machine::exists ( assets_open_path.get ( ) ) ? 0 : formats::reference_copy_depth;

	if ( formats::copy_with_references ( assets_archive, assets_pick, folder.text ( ), depth, copied ) <= 0 )
		return false;

	main_file.add ( copied [ 0 ].disk_path.get ( ) );
	count = copied.count ( );

	return true;

}

void browser::browser::assets_open_in_kiln ( ) {

	staple::writer main_file;
	staple::writer program;
	int32_t count = 0;

	if ( !assets_kiln_extract ( main_file, count ) ) {

		assets_note.set ( L"The file could not be extracted for Kiln." );

		return;

	}

	bool found = kiln_default_path ( program ) && machine::exists ( program.text ( ) );

	if ( !found && assets_kiln_path.length && machine::exists ( assets_kiln_path.text ) ) {

		program.clear ( );
		program.add ( assets_kiln_path.text );
		found = true;

	}

	staple::writer note;
	staple::writer arguments;
	const wchar_t* path = assets_archive.entries [ static_cast < size_t > ( assets_pick ) ].path.get ( );

	if ( !assets_open_path.empty ( ) && machine::exists ( assets_open_path.get ( ) ) )
		arguments.add ( L"--archive \"" ).add ( assets_open_path.get ( ) ).add ( L"\" " );

	arguments.add ( L"\"" ).add ( main_file.text ( ) ).add ( L"\"" );
	const wchar_t* leaf = path;

	for ( const wchar_t* at = path; *at; at++ )
		leaf = *at == L'/' ? at + 1 : leaf;

	note.add ( L"Extracted " ).number ( count ).add ( count == 1 ? L" file into %TEMP%\\sourcerer-kiln\\" : L" files into %TEMP%\\sourcerer-kiln\\" );

	for ( const wchar_t* at = leaf; *at && *at != L'.'; at++ )
		note.add ( *at );

	if ( !found )
		note.add ( L". Kiln was not found; set Kiln.exe in the field under the export folder." );
	else if ( owner->argument ( L"--script-file" ) )
		note.add ( L". Captures do not start Kiln." );
	else if ( machine::start_program ( program.text ( ), arguments.text ( ) ) )
		note.add ( L" and opened it in Kiln." );
	else
		note.add ( L". Kiln could not be started." );

	assets_note.set ( note.text ( ) );

}