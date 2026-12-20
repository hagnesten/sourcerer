#include "formats/zip/zip.h"
#include "staple/inflate/inflate.h"
#include "staple/lzma/lzma.h"

bool formats::unpack_zip_lzma ( const uint8_t* data, uint64_t size, uint64_t plain, staple::list < uint8_t >& out ) {

	if ( size < 9 || read_u16 ( data + 2 ) != 5 )
		return false;

	staple::list < uint8_t > framed;

	framed.resize_raw ( static_cast < size_t > ( size - 4 + 8 ) );

	for ( int32_t i = 0; i < 5; i++ )
		framed [ static_cast < size_t > ( i ) ] = data [ 4 + i ];

	for ( int32_t i = 0; i < 8; i++ )
		framed [ static_cast < size_t > ( 5 + i ) ] = static_cast < uint8_t > ( plain >> ( i * 8 ) );

	for ( uint64_t i = 9; i < size; i++ )
		framed [ static_cast < size_t > ( i + 4 ) ] = data [ i ];

	return staple::lzma_decode ( framed.data ( ), static_cast < uint64_t > ( framed.count ( ) ), out, plain );

}

bool formats::unpack_source_lzma ( const uint8_t* data, uint64_t size, staple::list < uint8_t >& out ) {

	if ( size < 17 || data [ 0 ] != 'L' || data [ 1 ] != 'Z' || data [ 2 ] != 'M' || data [ 3 ] != 'A' )
		return false;

	uint64_t plain = read_u32 ( data + 4 );
	uint64_t packed = read_u32 ( data + 8 );

	if ( 17 + packed > size )
		packed = size - 17;

	staple::list < uint8_t > framed;

	framed.resize_raw ( static_cast < size_t > ( packed + 13 ) );

	for ( int32_t i = 0; i < 5; i++ )
		framed [ static_cast < size_t > ( i ) ] = data [ 12 + i ];

	for ( int32_t i = 0; i < 8; i++ )
		framed [ static_cast < size_t > ( 5 + i ) ] = static_cast < uint8_t > ( plain >> ( i * 8 ) );

	for ( uint64_t i = 0; i < packed; i++ )
		framed [ static_cast < size_t > ( 13 + i ) ] = data [ 17 + i ];

	return staple::lzma_decode ( framed.data ( ), static_cast < uint64_t > ( framed.count ( ) ), out, plain );

}

bool formats::open_zip ( const uint8_t* data, uint64_t size, uint64_t base, asset_archive& out ) {

	if ( !data || size < zip_end_bytes )
		return false;

	uint64_t end = 0;
	bool found = false;
	uint64_t lowest = size > zip_end_bytes + zip_comment_limit ? size - zip_end_bytes - zip_comment_limit : 0;

	for ( uint64_t at = size - zip_end_bytes + 1; at-- > lowest; ) {

		if ( read_u32 ( data + at ) == zip_end_magic ) {

			end = at;
			found = true;

			break;

		}

	}

	if ( !found )
		return false;

	uint32_t count = read_u16 ( data + end + 10 );
	uint64_t at = read_u32 ( data + end + 16 );

	for ( uint32_t i = 0; i < count; i++ ) {

		if ( at + zip_central_bytes > size || read_u32 ( data + at ) != zip_central_magic )
			return !out.entries.empty ( );

		uint32_t method = read_u16 ( data + at + 10 );
		uint64_t packed = read_u32 ( data + at + 20 );
		uint64_t plain = read_u32 ( data + at + 24 );
		uint32_t name_length = read_u16 ( data + at + 28 );
		uint32_t extra_length = read_u16 ( data + at + 30 );
		uint32_t comment_length = read_u16 ( data + at + 32 );
		uint64_t local = read_u32 ( data + at + 42 );

		if ( at + zip_central_bytes + name_length > size )
			return !out.entries.empty ( );

		staple::text name;

		widen_ascii ( reinterpret_cast < const char* > ( data + at + zip_central_bytes ), static_cast < int32_t > ( name_length ), name );
		at += zip_central_bytes + name_length + extra_length + comment_length;

		if ( !name_length || name.get ( ) [ name_length - 1 ] == L'/' )
			continue;

		asset_entry& entry = out.entries.emplace ( );
		staple::writer clean;

		for ( const wchar_t* c = name.get ( ); *c; c++ )
			clean.add ( *c == L'\\' ? L'/' : *c );

		entry.path.set ( clean.text ( ) );
		entry.offset = base + local;
		entry.packed = packed;
		entry.size = plain;
		entry.extra = method;
		entry.part = -1;
		entry.method = method == zip_method_stored ? pack_method::STORED : ( method == zip_method_deflate ? pack_method::DEFLATE : ( method == zip_method_lzma ? pack_method::LZMA : pack_method::UNSUPPORTED ) );

	}

	if ( out.format == archive_format::NONE )
		out.format = archive_format::ZIP;

	return !out.entries.empty ( );

}

bool formats::extract_zip ( const asset_archive& archive, const asset_entry& entry, staple::list < uint8_t >& out ) {

	uint64_t size = 0;
	const uint8_t* data = main_bytes ( archive, size );
	uint64_t start = entry.offset;

	if ( !data )
		return false;

	if ( entry.extra != zip_raw_entry ) {

		if ( start + zip_local_bytes > size || read_u32 ( data + start ) != zip_local_magic )
			return false;

		start += zip_local_bytes + read_u16 ( data + start + 26 ) + read_u16 ( data + start + 28 );

	}

	if ( start + entry.packed > size )
		return false;

	if ( entry.method == pack_method::STORED ) {

		out.resize_raw ( static_cast < size_t > ( entry.packed ) );

		for ( uint64_t i = 0; i < entry.packed; i++ )
			out [ static_cast < size_t > ( i ) ] = data [ start + i ];

		return true;

	}

	if ( entry.method == pack_method::DEFLATE )
		return staple::inflate ( data + start, entry.packed, out, entry.size ) && static_cast < uint64_t > ( out.count ( ) ) == entry.size;

	if ( entry.method == pack_method::LZMA )
		return unpack_zip_lzma ( data + start, entry.packed, entry.size, out );

	return false;

}