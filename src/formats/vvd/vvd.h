#pragma once

#include "formats/vmdl/vmdl.h"

namespace formats {

	constexpr uint32_t vvd_signature = 0x56534449;

	constexpr uint64_t vvd_header_bytes = 64;

	constexpr uint64_t vvd_vertex_bytes = 48;

	constexpr uint64_t vvd_fixup_bytes = 12;

	constexpr int32_t vvd_vertex_limit = 4000000;

	bool read_vvd ( const uint8_t* data, uint64_t size, staple::list < model_vertex >& out, int32_t& lods );

	void vvd_vertex ( const uint8_t* source, model_vertex& out );

	void source_to_view ( const float* source, float* out );

}