#pragma once

#include "formats/model/model.h"

namespace formats {

	constexpr uint32_t zip_local_magic = 0x04034B50;

	constexpr uint32_t zip_central_magic = 0x02014B50;

	constexpr uint32_t zip_end_magic = 0x06054B50;

	constexpr uint64_t zip_end_bytes = 22;

	constexpr uint64_t zip_central_bytes = 46;

	constexpr uint64_t zip_local_bytes = 30;

	constexpr uint64_t zip_comment_limit = 65535;

	constexpr uint32_t zip_method_stored = 0;

	constexpr uint32_t zip_method_deflate = 8;

	constexpr uint32_t zip_method_lzma = 14;

	constexpr uint64_t zip_raw_entry = 0xFFFFFFFFull;

	bool open_zip ( const uint8_t* data, uint64_t size, uint64_t base, asset_archive& out );

	bool extract_zip ( const asset_archive& archive, const asset_entry& entry, staple::list < uint8_t >& out );

	bool unpack_source_lzma ( const uint8_t* data, uint64_t size, staple::list < uint8_t >& out );

	bool unpack_zip_lzma ( const uint8_t* data, uint64_t size, uint64_t plain, staple::list < uint8_t >& out );

}