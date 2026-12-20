#include "staple/files/files.h"
#include "staple/text/text.h"
#include "staple/strings/strings.h"
#include "machine/files/files.h"

machine::lock files::queue_lock;

machine::lock files::disk_lock;

void* files::writer = nullptr;

machine::signal files::writer_wake;

uint32_t files::writer_loop ( void* ) {

	while ( true ) {

		writer_wake.wait ( );
		flush_pending ( );

	}

	return 0;

}

const wchar_t* files::folder ( ) {

	static wchar_t path [ 600 ] = { };

	if ( path [ 0 ] )
		return path;

	if ( !machine::settings_folder ( path, 600 ) ) {

		path [ 0 ] = L'.';
		path [ 1 ] = 0;

		return path;

	}

	machine::make_folder ( path );

	return path;

}

bool files::read ( const wchar_t* path, staple::list < char >& result ) {

	return read_limited ( path, result, 16 * 1024 * 1024 );

}

bool files::read_limited ( const wchar_t* path, staple::list < char >& result, int64_t limit ) {

	result.clear ( );

	int64_t file = machine::open_read ( path );

	if ( file == machine::no_file )
		return false;

	int64_t size = machine::file_size ( file );

	if ( size < 0 || size > limit ) {

		machine::close ( file );

		return false;

	}

	result.resize ( static_cast < size_t > ( size ) + 1 );

	int64_t done = machine::read ( file, result.data ( ), static_cast < uint64_t > ( size ) );

	machine::close ( file );

	if ( done < 0 )
		done = 0;

	result [ static_cast < size_t > ( done ) ] = 0;
	result.resize ( static_cast < size_t > ( done ) + 1 );

	return done == size;

}

bool files::write ( const wchar_t* path, const char* data, int32_t size ) {

	wchar_t temporary [ 600 ];
	int32_t length = 0;

	for ( ; path [ length ] && length < 590; length++ )
		temporary [ length ] = path [ length ];

	const wchar_t* suffix = L".new";

	for ( int32_t i = 0; suffix [ i ]; i++ )
		temporary [ length++ ] = suffix [ i ];

	temporary [ length ] = 0;

	int64_t file = machine::open_write ( temporary );

	if ( file == machine::no_file )
		return false;

	int64_t done = machine::write ( file, data, static_cast < uint64_t > ( size ) );
	bool ok = done == size && machine::flush ( file );

	machine::close ( file );

	if ( !ok ) {

		machine::remove_file ( temporary );

		return false;

	}

	return machine::replace_file ( temporary, path );

}

staple::text files::pending_path;

staple::list < char > files::pending_data;

bool files::pending = false;

void files::flush_pending ( ) {

	staple::text path;
	staple::list < char > data;
	bool have = false;

	disk_lock.enter ( );
	queue_lock.enter ( );

	if ( pending ) {

		path = pending_path;
		data = staple::move ( pending_data );
		pending = false;
		have = true;

	}

	queue_lock.leave ( );

	if ( have )
		write ( path.get ( ), data.data ( ), data.count ( ) );

	disk_lock.leave ( );

}

void files::write_later ( const wchar_t* path, const char* data, int32_t size ) {

	queue_lock.enter ( );

	if ( pending && !staple::same_text ( pending_path.get ( ), path ) ) {

		queue_lock.leave ( );
		flush_pending ( );
		queue_lock.enter ( );

	}

	pending_path.set ( path );
	pending_data.resize ( static_cast < size_t > ( size ) );

	for ( int32_t i = 0; i < size; i++ )
		pending_data [ static_cast < size_t > ( i ) ] = data [ i ];

	pending = true;

	if ( !writer ) {

		writer_wake.prepare ( );
		writer = machine::start_thread ( &writer_loop, nullptr );

	}

	queue_lock.leave ( );

	if ( writer )
		writer_wake.raise ( );
	else
		flush_pending ( );

}

void files::settle ( ) {

	flush_pending ( );

}