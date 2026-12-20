#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"

namespace formats {

	constexpr uint32_t resource_data_fourcc = 0x41544144u;

	constexpr uint16_t resource_header_version = 12;

	constexpr uint32_t resource_header_size = 16;

	constexpr uint32_t resource_entry_size = 12;

	constexpr uint32_t resource_write_block_limit = 4096;

	struct resource_block_out {

		uint32_t fourcc = 0;
		staple::list < uint8_t > data;

	};

	bool read_resource_blocks ( const uint8_t* data, uint64_t size, staple::list < resource_block_out >& out, uint16_t& version );

	void write_resource ( const staple::list < resource_block_out >& blocks, uint16_t version, staple::list < uint8_t >& out );

	void build_particle_resource ( const uint8_t* original, uint64_t original_size, const staple::list < uint8_t >& kv3, staple::list < uint8_t >& out );

}