#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"

namespace staple {

	constexpr int32_t lz4_hash_bits = 14;

	constexpr int32_t lz4_min_match = 4;

	constexpr int32_t lz4_last_literals = 5;

	constexpr int32_t lz4_match_guard = 12;

	constexpr uint32_t lz4_max_offset = 65535;

	void lz4_length ( staple::list < uint8_t >& out, uint32_t value );

	void lz4_compress ( const uint8_t* data, uint32_t size, staple::list < uint8_t >& out );

}