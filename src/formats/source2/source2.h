#pragma once

#include "formats/model/model.h"
#include "decoders/images/images.h"

namespace formats {

	constexpr int32_t vtex_dxt1 = 1;

	constexpr int32_t vtex_dxt5 = 2;

	constexpr int32_t vtex_rgba8888 = 4;

	constexpr int32_t vtex_bgra8888 = 28;

	bool find_resource_block ( const uint8_t* data, uint64_t size, const char* name, uint64_t& offset, uint64_t& length );

	uint64_t vtex_mip_bytes ( int32_t format, int32_t width, int32_t height );

	bool decode_vtex ( const uint8_t* data, uint64_t size, decoders::picture& out, staple::text& problem );

	constexpr int32_t vtex_bc7 = 20;

	constexpr uint32_t vtex_extra_compressed = 4;

	struct vtex_info {

		int32_t width = 0;
		int32_t height = 0;
		int32_t format = 0;
		int32_t mips = 0;
		uint64_t data_at = 0;
		bool compressed = false;
		staple::list < uint32_t > packed_sizes;

	};

	bool read_vtex_info ( const uint8_t* data, uint64_t size, vtex_info& out );

	bool vtex_block_format ( int32_t format, int32_t& block_bytes );

	uint64_t vtex_level_bytes ( int32_t format, int32_t width, int32_t height );

	bool vtex_top_level ( const uint8_t* data, uint64_t size, vtex_info& info, staple::list < uint8_t >& out, staple::text& problem );

}