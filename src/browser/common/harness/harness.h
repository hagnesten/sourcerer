#pragma once

#include "frame/link/api.h"
#include "staple/list/list.h"
#include "staple/writer/writer.h"
#include "formats/model/model.h"

namespace harness {

	extern link::host* bound;

	void bind ( link::host& owner );

	const wchar_t* argument ( const wchar_t* name );

	uint64_t number_argument ( const wchar_t* name, uint64_t fallback );

	void append ( staple::list < char >& out, const staple::writer& line );

	void write_text ( const wchar_t* path, const staple::list < char >& out );

	void map_archive_parts ( const wchar_t* path, formats::asset_archive& archive );

}