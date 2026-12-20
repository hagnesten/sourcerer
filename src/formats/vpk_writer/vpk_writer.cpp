#include "formats/vpk_writer/vpk_writer.h"
#include "formats/writers/writers.h"
#include "machine/files/files.h"
#include "staple/inflate/inflate.h"
#include "staple/md5/md5.h"
#include "staple/sort/sort.h"
#include "staple/strings/strings.h"
#include "staple/utf8/utf8.h"

void formats::vpk_split_path ( const wchar_t* path, vpk_placed& out ) {

	staple::writer clean;

	for ( const wchar_t* at = path; at && *at; at++ ) {

		wchar_t c = *at == L'\\' ? L'/' : staple::fold_case ( *at );

		if ( c == L'/' && !clean.size ( ) )
			continue;

		clean.add ( c );

	}

	const wchar_t* text = clean.text ( );
	int32_t length = clean.size ( );
	int32_t slash = -1;
	int32_t dot = -1;

	for ( int32_t i = 0; i < length; i++ ) {

		slash = text [ i ] == L'/' ? i : slash;
		dot = text [ i ] == L'.' ? i : dot;

	}

	dot = dot > slash ? dot : -1;

	staple::writer folder;
	staple::writer name;
	staple::writer extension;

	for ( int32_t i = 0; i < slash; i++ )
		folder.add ( text [ i ] );

	for ( int32_t i = slash + 1; i < ( dot >= 0 ? dot : length ); i++ )
		name.add ( text [ i ] );

	for ( int32_t i = dot + 1; dot >= 0 && i < length; i++ )
		extension.add ( text [ i ] );

	out.folder.set ( folder.size ( ) ? folder.text ( ) : L" " );
	out.name.set ( name.text ( ) );
	out.extension.set ( extension.size ( ) ? extension.text ( ) : L" " );

}

bool formats::vpk_placed_before ( const vpk_placed& a, const vpk_placed& b ) {

	int32_t order = staple::compare_folded ( a.extension.get ( ), b.extension.get ( ) );

	if ( !order )
		order = staple::compare_folded ( a.folder.get ( ), b.folder.get ( ) );

	if ( !order )
		order = staple::compare_folded ( a.name.get ( ), b.name.get ( ) );

	return order < 0;

}

bool formats::vpk_plan_inputs ( const staple::list < vpk_input >& files, staple::list < vpk_placed >& placed ) {

	staple::list < vpk_placed > sorted;

	placed.clear ( );

	for ( int32_t i = 0; i < files.count ( ); i++ ) {

		vpk_placed& item = sorted.emplace ( );

		item.input = i;
		vpk_split_path ( files [ static_cast < size_t > ( i ) ].path.get ( ), item );

		if ( item.name.empty ( ) )
			return false;

	}

	staple::sort ( sorted.data ( ), sorted.count ( ), vpk_placed_before );

	for ( int32_t i = 0; i < sorted.count ( ); i++ ) {

		const vpk_placed& item = sorted [ static_cast < size_t > ( i ) ];

		if ( !placed.empty ( ) && !vpk_placed_before ( placed.back ( ), item ) && !vpk_placed_before ( item, placed.back ( ) ) ) {

			if ( item.input > placed.back ( ).input )
				placed.back ( ) = item;

			continue;

		}

		placed.push ( item );

	}

	return true;

}

uint64_t formats::vpk_input_size ( const vpk_input& input ) {

	if ( input.archive )
		return input.entry >= 0 && input.entry < input.archive->entries.count ( ) ? input.archive->entries [ static_cast < size_t > ( input.entry ) ].size : 0;

	if ( input.source.empty ( ) )
		return static_cast < uint64_t > ( input.bytes.count ( ) );

	int64_t file = machine::open_read ( input.source.get ( ) );

	if ( file == machine::no_file )
		return 0;

	int64_t size = machine::file_size ( file );

	machine::close ( file );

	return size > 0 ? static_cast < uint64_t > ( size ) : 0;

}

bool formats::vpk_load_input ( const vpk_input& input, staple::list < uint8_t >& out ) {

	out.clear ( );

	if ( input.archive )
		return input.entry >= 0 && input.entry < input.archive->entries.count ( ) && extract_asset ( *input.archive, input.entry, out );

	if ( input.source.empty ( ) ) {

		out = input.bytes;

		return true;

	}

	int64_t file = machine::open_read ( input.source.get ( ) );

	if ( file == machine::no_file )
		return false;

	int64_t size = machine::file_size ( file );

	if ( size < 0 ) {

		machine::close ( file );

		return false;

	}

	out.resize ( static_cast < size_t > ( size ) );

	int64_t done = size ? machine::read ( file, out.data ( ), static_cast < uint64_t > ( size ) ) : 0;

	machine::close ( file );

	return done == size;

}

void formats::vpk_put_name ( staple::list < uint8_t >& out, const wchar_t* text ) {

	char bytes [ 8 ];

	for ( const wchar_t* at = text; at && *at; at++ ) {

		int32_t length = staple::utf8_from_wide ( at, 1, bytes, 8 );

		for ( int32_t k = 0; k < length; k++ )
			out.push ( static_cast < uint8_t > ( bytes [ k ] ) );

	}

	out.push ( 0 );

}

void formats::vpk_build_tree ( const staple::list < vpk_placed >& placed, staple::list < uint8_t >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < placed.count ( ); i++ ) {

		const vpk_placed& item = placed [ static_cast < size_t > ( i ) ];
		const vpk_placed* last = i ? &placed [ static_cast < size_t > ( i - 1 ) ] : nullptr;
		bool new_extension = !last || !staple::same_text ( last->extension.get ( ), item.extension.get ( ) );
		bool new_folder = new_extension || !staple::same_text ( last->folder.get ( ), item.folder.get ( ) );

		if ( last && new_folder )
			out.push ( 0 );

		if ( last && new_extension )
			out.push ( 0 );

		if ( new_extension )
			vpk_put_name ( out, item.extension.get ( ) );

		if ( new_folder )
			vpk_put_name ( out, item.folder.get ( ) );

		vpk_put_name ( out, item.name.get ( ) );
		put_u32 ( out, item.crc );
		put_u16 ( out, 0 );
		put_u16 ( out, static_cast < uint32_t > ( item.part ) );
		put_u32 ( out, static_cast < uint32_t > ( item.offset ) );
		put_u32 ( out, static_cast < uint32_t > ( item.size ) );
		put_u16 ( out, vpk_entry_end );

	}

	if ( !placed.empty ( ) ) {

		out.push ( 0 );
		out.push ( 0 );

	}

	out.push ( 0 );

}

void formats::vpk_chunk_records ( const uint8_t* data, uint64_t size, int32_t part, staple::list < uint8_t >& out ) {

	for ( uint64_t at = 0; at < size; at += vpk_md5_chunk ) {

		uint64_t length = size - at < vpk_md5_chunk ? size - at : vpk_md5_chunk;
		uint8_t digest [ 16 ];

		staple::md5 ( data + at, length, digest );
		put_u32 ( out, static_cast < uint32_t > ( part ) );
		put_u32 ( out, static_cast < uint32_t > ( at ) );
		put_u32 ( out, static_cast < uint32_t > ( length ) );

		for ( int32_t k = 0; k < 16; k++ )
			out.push ( digest [ k ] );

	}

}

void formats::vpk_put_header ( staple::list < uint8_t >& out, int32_t version, uint32_t tree_size, uint32_t data_size ) {

	out.clear ( );
	put_u32 ( out, vpk_signature );
	put_u32 ( out, static_cast < uint32_t > ( version ) );
	put_u32 ( out, tree_size );

	if ( version != 2 )
		return;

	put_u32 ( out, data_size );
	put_u32 ( out, 0 );
	put_u32 ( out, vpk_other_md5_size );
	put_u32 ( out, 0 );

}

void formats::vpk_finish_v2 ( staple::list < uint8_t >& file, uint32_t tree_size, const staple::list < uint8_t >& archive_md5 ) {

	uint32_t section = static_cast < uint32_t > ( archive_md5.count ( ) );
	uint8_t digest [ 16 ];

	for ( int32_t i = 0; i < 4; i++ )
		file [ static_cast < size_t > ( 16 + i ) ] = static_cast < uint8_t > ( section >> ( i * 8 ) );

	put_bytes ( file, archive_md5 );
	staple::md5 ( file.data ( ) + vpk_v2_header, tree_size, digest );

	for ( int32_t k = 0; k < 16; k++ )
		file.push ( digest [ k ] );

	staple::md5 ( archive_md5.data ( ), static_cast < uint64_t > ( archive_md5.count ( ) ), digest );

	for ( int32_t k = 0; k < 16; k++ )
		file.push ( digest [ k ] );

	staple::md5 ( file.data ( ), static_cast < uint64_t > ( file.count ( ) ), digest );

	for ( int32_t k = 0; k < 16; k++ )
		file.push ( digest [ k ] );

}

bool formats::build_vpk_single ( const staple::list < vpk_input >& files, int32_t version, staple::list < uint8_t >& out ) {

	staple::list < vpk_placed > placed;
	staple::list < uint8_t > data;
	staple::list < uint8_t > tree;
	staple::list < uint8_t > records;

	out.clear ( );

	if ( !vpk_plan_inputs ( files, placed ) )
		return false;

	for ( vpk_placed& item : placed ) {

		staple::list < uint8_t > bytes;

		if ( !vpk_load_input ( files [ static_cast < size_t > ( item.input ) ], bytes ) )
			return false;

		item.crc = staple::crc32 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) );
		item.part = vpk_inline_archive;
		item.offset = static_cast < uint64_t > ( data.count ( ) );
		item.size = static_cast < uint64_t > ( bytes.count ( ) );
		put_bytes ( data, bytes );

	}

	vpk_build_tree ( placed, tree );
	vpk_put_header ( out, version, static_cast < uint32_t > ( tree.count ( ) ), static_cast < uint32_t > ( data.count ( ) ) );
	put_bytes ( out, tree );
	put_bytes ( out, data );

	if ( version == 2 ) {

		vpk_chunk_records ( data.data ( ), static_cast < uint64_t > ( data.count ( ) ), vpk_inline_archive, records );
		vpk_finish_v2 ( out, static_cast < uint32_t > ( tree.count ( ) ), records );

	}

	return true;

}

void formats::vpk_part_path ( const wchar_t* base, int32_t part, staple::writer& out ) {

	out.add ( base ).add ( L"_" ).add ( part < 100 ? L"0" : L"" ).add ( part < 10 ? L"0" : L"" ).number ( part ).add ( L".vpk" );

}

bool formats::write_bytes_file ( const wchar_t* path, const uint8_t* data, uint64_t size ) {

	int64_t file = machine::open_write ( path );

	if ( file == machine::no_file )
		return false;

	int64_t done = size ? machine::write ( file, data, size ) : 0;
	bool ok = done == static_cast < int64_t > ( size ) && machine::flush ( file );

	machine::close ( file );

	return ok;

}

bool formats::write_vpk ( const staple::list < vpk_input >& files, const wchar_t* base, const vpk_options& options, vpk_report& out ) {

	out = vpk_report ( );

	if ( files.empty ( ) ) {

		out.problem.set ( L"There are no files to pack." );

		return false;

	}

	if ( !options.split ) {

		staple::list < uint8_t > single;
		staple::writer path;

		path.add ( base ).add ( L".vpk" );

		if ( !build_vpk_single ( files, options.version, single ) ) {

			out.problem.set ( L"A file could not be read." );

			return false;

		}

		if ( !write_bytes_file ( path.text ( ), single.data ( ), static_cast < uint64_t > ( single.count ( ) ) ) ) {

			out.problem.set ( staple::writer ( ).add ( L"Could not write " ).add ( path.text ( ) ).text ( ) );

			return false;

		}

		staple::list < vpk_placed > placed;

		vpk_plan_inputs ( files, placed );
		out.main_path.set ( path.text ( ) );
		out.files = placed.count ( );
		out.bytes = static_cast < uint64_t > ( single.count ( ) );

		return true;

	}

	staple::list < vpk_placed > placed;
	staple::list < uint8_t > part;
	staple::list < uint8_t > records;
	int32_t part_index = 0;

	if ( !vpk_plan_inputs ( files, placed ) ) {

		out.problem.set ( L"A file has no name." );

		return false;

	}

	auto flush = [ & ] ( ) {

		staple::writer path;

		vpk_part_path ( base, part_index, path );

		if ( !write_bytes_file ( path.text ( ), part.data ( ), static_cast < uint64_t > ( part.count ( ) ) ) ) {

			out.problem.set ( staple::writer ( ).add ( L"Could not write " ).add ( path.text ( ) ).text ( ) );

			return false;

		}

		if ( options.version == 2 )
			vpk_chunk_records ( part.data ( ), static_cast < uint64_t > ( part.count ( ) ), part_index, records );

		out.bytes += static_cast < uint64_t > ( part.count ( ) );
		part.clear ( );
		part_index++;

		return true;

	};

	for ( vpk_placed& item : placed ) {

		staple::list < uint8_t > bytes;

		if ( !vpk_load_input ( files [ static_cast < size_t > ( item.input ) ], bytes ) ) {

			out.problem.set ( staple::writer ( ).add ( L"Could not read " ).add ( files [ static_cast < size_t > ( item.input ) ].path.get ( ) ).text ( ) );

			return false;

		}

		if ( !part.empty ( ) && static_cast < uint64_t > ( part.count ( ) ) + static_cast < uint64_t > ( bytes.count ( ) ) > options.part_limit && !flush ( ) )
			return false;

		item.crc = staple::crc32 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) );
		item.part = part_index;
		item.offset = static_cast < uint64_t > ( part.count ( ) );
		item.size = static_cast < uint64_t > ( bytes.count ( ) );
		put_bytes ( part, bytes );

	}

	if ( !part.empty ( ) && !flush ( ) )
		return false;

	staple::list < uint8_t > tree;
	staple::list < uint8_t > directory;
	staple::writer path;

	vpk_build_tree ( placed, tree );
	vpk_put_header ( directory, options.version, static_cast < uint32_t > ( tree.count ( ) ), 0 );
	put_bytes ( directory, tree );

	if ( options.version == 2 )
		vpk_finish_v2 ( directory, static_cast < uint32_t > ( tree.count ( ) ), records );

	path.add ( base ).add ( L"_dir.vpk" );

	if ( !write_bytes_file ( path.text ( ), directory.data ( ), static_cast < uint64_t > ( directory.count ( ) ) ) ) {

		out.problem.set ( staple::writer ( ).add ( L"Could not write " ).add ( path.text ( ) ).text ( ) );

		return false;

	}

	out.main_path.set ( path.text ( ) );
	out.files = placed.count ( );
	out.parts = part_index;
	out.bytes += static_cast < uint64_t > ( directory.count ( ) );

	return true;

}

void formats::vpk_walk_folder ( const wchar_t* root, const wchar_t* relative, int32_t depth, staple::list < vpk_input >& out ) {

	staple::list < machine::folder_entry > found;
	staple::writer here;

	here.add ( root );

	if ( relative [ 0 ] )
		here.add ( L"\\" ).add ( relative );

	if ( depth > vpk_walk_depth || !machine::list_folder ( here.text ( ), found ) )
		return;

	for ( const machine::folder_entry& item : found ) {

		if ( out.count ( ) >= vpk_walk_limit )
			return;

		staple::writer inner;
		staple::writer full;

		if ( relative [ 0 ] )
			inner.add ( relative ).add ( L"\\" );

		inner.add ( item.name.get ( ) );

		if ( item.folder ) {

			vpk_walk_folder ( root, inner.text ( ), depth + 1, out );

			continue;

		}

		vpk_input& made = out.emplace ( );

		full.add ( root ).add ( L"\\" ).add ( inner.text ( ) );
		made.source.set ( full.text ( ) );
		made.path.set ( inner.text ( ) );

	}

}