#pragma once

#include "formats/model/model.h"

namespace formats {

	constexpr int32_t lookup_entry_bits = 24;

	constexpr uint64_t lookup_entry_mask = ( 1ull << lookup_entry_bits ) - 1ull;

	uint64_t path_hash ( const wchar_t* path );

	void index_archive ( asset_archive& archive );

	int32_t find_entry ( asset_archive& archive, const wchar_t* path );

	bool read_entry ( asset_archive& archive, const wchar_t* path, staple::list < uint8_t >& out );

}