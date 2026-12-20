#pragma once

#include "formats/model/model.h"

namespace formats {

	constexpr int32_t unity_class_texture = 28;

	constexpr int32_t unity_class_mesh = 43;

	constexpr int32_t unity_class_text = 49;

	constexpr int32_t unity_class_audio = 83;

	uint32_t read_u32_be ( const uint8_t* data );

	uint64_t read_u64_be ( const uint8_t* data );

	bool lz4_block ( const uint8_t* in, uint64_t size, uint8_t* out, uint64_t out_size );

	bool lz4_chain ( const uint8_t* in, uint64_t size, uint8_t* out, uint64_t start, uint64_t out_size, uint64_t& written );

	bool unpack_blocks ( const uint8_t* in, uint64_t size, int32_t method, uint64_t out_size, staple::list < uint8_t >& out );

	bool open_unity ( const uint8_t* data, uint64_t size, asset_archive& out );

	bool open_serialized ( const uint8_t* data, uint64_t size, int32_t node, const wchar_t* label, asset_archive& out );

	bool extract_unity ( const asset_archive& archive, const asset_entry& entry, staple::list < uint8_t >& out );

	const wchar_t* unity_class_name ( int32_t id );

}