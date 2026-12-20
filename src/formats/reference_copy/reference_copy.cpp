#include "formats/reference_copy/reference_copy.h"
#include "formats/archive_index/archive_index.h"
#include "formats/resource/resource.h"
#include "formats/vpk_writer/vpk_writer.h"
#include "machine/files/files.h"

void formats::disk_path_for ( const wchar_t* folder, const wchar_t* archive_path, staple::writer& out ) {

	out.add ( folder );

	if ( out.size ( ) && out.text ( ) [ out.size ( ) - 1 ] != L'\\' && out.text ( ) [ out.size ( ) - 1 ] != L'/' )
		out.add ( L"\\" );

	for ( const wchar_t* at = archive_path; *at; at++ )
		out.add ( *at == L'/' ? L'\\' : ( *at == L':' ? L'_' : *at ) );

}

bool formats::make_parent_folders ( const wchar_t* file_path ) {

	staple::writer prefix;

	for ( int32_t i = 0; file_path [ i ]; i++ ) {

		wchar_t c = file_path [ i ];

		if ( ( c == L'\\' || c == L'/' ) && i > 2 && !machine::is_folder ( prefix.text ( ) ) && !machine::make_folder ( prefix.text ( ) ) )
			return false;

		prefix.add ( c );

	}

	return true;

}

int32_t formats::find_reference ( asset_archive& archive, const wchar_t* name ) {

	int32_t found = find_entry ( archive, staple::writer ( ).add ( name ).add ( L"_c" ).text ( ) );

	return found >= 0 ? found : find_entry ( archive, name );

}

bool formats::copy_entry_to ( const asset_archive& archive, int32_t entry, const wchar_t* folder, staple::list < uint8_t >& bytes, staple::text& written ) {

	staple::writer path;

	bytes.clear ( );

	if ( entry < 0 || entry >= archive.entries.count ( ) || !extract_asset ( archive, entry, bytes ) )
		return false;

	disk_path_for ( folder, archive.entries [ static_cast < size_t > ( entry ) ].path.get ( ), path );

	if ( !make_parent_folders ( path.text ( ) ) || !write_bytes_file ( path.text ( ), bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) )
		return false;

	written.set ( path.text ( ) );

	return true;

}

int32_t formats::copy_with_references ( asset_archive& archive, int32_t entry, const wchar_t* folder, int32_t depth, staple::list < copied_file >& out ) {

	staple::list < int32_t > level;
	staple::list < int32_t > next;

	out.clear ( );
	level.push ( entry );

	for ( int32_t round = 0; round <= depth && !level.empty ( ); round++ ) {

		next.clear ( );

		for ( int32_t item : level ) {

			bool seen = false;

			for ( const copied_file& done : out )
				seen = seen || done.entry == item;

			if ( seen || out.count ( ) >= reference_copy_limit )
				continue;

			staple::list < uint8_t > bytes;
			staple::text written;
			resource_info info;

			if ( !copy_entry_to ( archive, item, folder, bytes, written ) )
				continue;

			copied_file& made = out.emplace ( );

			made.entry = item;
			made.disk_path = written;

			if ( round == depth || !read_resource ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) )
				continue;

			for ( const resource_reference& reference : info.references ) {

				int32_t found = find_reference ( archive, reference.name.get ( ) );

				if ( found >= 0 )
					next.push ( found );

			}

		}

		level = next;

	}

	return out.count ( );

}