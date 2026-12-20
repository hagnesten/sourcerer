#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "staple/text/text.h"
#include "formats/kv3_edit/kv3_edit.h"
#include "formats/resource/resource.h"

namespace formats {

	constexpr int32_t kv3_adopt_depth = 64;

	int32_t resource_data_block ( const uint8_t* data, uint64_t size, const resource_info& info );

	bool resource_data_tree ( const uint8_t* data, uint64_t size, kv3_tree& out );

	bool resource_data_text ( const uint8_t* data, uint64_t size, staple::list < char >& out );

	void kv3_adopt_types ( const kv3_tree& original, int32_t left, kv3_tree& edited, int32_t right, int32_t depth );

	bool compile_kv3_resource ( const uint8_t* original, uint64_t original_size, const uint8_t* text, uint64_t text_size, staple::list < uint8_t >& out, staple::text& problem );

}