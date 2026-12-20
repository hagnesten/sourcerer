#pragma once

#include "formats/model/model.h"

namespace formats {

	constexpr uint32_t vpk_signature = 0x55AA1234;

	constexpr int32_t vpk_inline_archive = 0x7FFF;

	constexpr uint64_t vpk_chunk_record = 28;

	bool open_vpk ( const uint8_t* data, uint64_t size, asset_archive& out );

	bool extract_vpk ( const asset_archive& archive, const asset_entry& entry, staple::list < uint8_t >& out );

	bool read_c_string ( const uint8_t* data, uint64_t size, uint64_t& at, staple::text& out );

}