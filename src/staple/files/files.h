#pragma once

#include "staple/list/list.h"
#include "staple/text/text.h"
#include "machine/threads/threads.h"

namespace files {

	extern machine::lock queue_lock;

	extern machine::lock disk_lock;

	extern void* writer;

	extern machine::signal writer_wake;

	uint32_t writer_loop ( void* );

	const wchar_t* folder ( );

	bool read ( const wchar_t* path, staple::list < char >& result );

	bool read_limited ( const wchar_t* path, staple::list < char >& result, int64_t limit );

	bool write ( const wchar_t* path, const char* data, int32_t size );

	void write_later ( const wchar_t* path, const char* data, int32_t size );

	void settle ( );

	extern staple::text pending_path;

	extern staple::list < char > pending_data;

	extern bool pending;

	void flush_pending ( );

}