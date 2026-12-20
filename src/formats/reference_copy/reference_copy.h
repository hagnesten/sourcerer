#pragma once

#include "formats/model/model.h"

namespace formats {

	constexpr int32_t reference_copy_depth = 2;

	constexpr int32_t reference_copy_limit = 4000;

	struct copied_file {

		int32_t entry = -1;
		staple::text disk_path;

	};

	void disk_path_for ( const wchar_t* folder, const wchar_t* archive_path, staple::writer& out );

	bool make_parent_folders ( const wchar_t* file_path );

	int32_t find_reference ( asset_archive& archive, const wchar_t* name );

	bool copy_entry_to ( const asset_archive& archive, int32_t entry, const wchar_t* folder, staple::list < uint8_t >& bytes, staple::text& written );

	int32_t copy_with_references ( asset_archive& archive, int32_t entry, const wchar_t* folder, int32_t depth, staple::list < copied_file >& out );

}