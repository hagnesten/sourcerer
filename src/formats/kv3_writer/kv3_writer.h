#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "staple/text/text.h"
#include "formats/kv3_edit/kv3_edit.h"

namespace formats {

	constexpr uint32_t kv3_write_magic = 0x4B563304u;

	constexpr uint32_t kv3_write_header = 72;

	constexpr uint32_t kv3_blob_marker = 0xFFEEDD00u;

	constexpr uint8_t kv3_format_generic [ 16 ] = { 0x7C, 0x16, 0x12, 0x74, 0xE9, 0x06, 0x98, 0x46, 0xAF, 0xF2, 0xE6, 0x3E, 0xB5, 0x90, 0x37, 0xE7 };

	struct kv3_streams {

		staple::list < uint8_t > bytes;
		staple::list < uint16_t > shorts;
		staple::list < uint32_t > ints;
		staple::list < uint64_t > doubles;
		staple::list < uint8_t > types;
		staple::list < staple::text > strings;
		staple::list < staple::list < uint8_t > > blobs;
		uint32_t objects = 0;
		uint32_t arrays = 0;

	};

	uint8_t kv3_pick_type ( const kv3_item& item );

	int32_t kv3_string_index ( kv3_streams& streams, const wchar_t* text );

	void kv3_put_type ( kv3_streams& streams, uint8_t type, uint8_t flag );

	uint8_t kv3_array_element ( const kv3_tree& tree, const kv3_item& item, uint8_t& flag );

	uint8_t kv3_value_type ( const kv3_tree& tree, const kv3_item& item );

	void kv3_put_value ( kv3_streams& streams, const kv3_tree& tree, int32_t item, uint8_t type );

	bool kv3_write_binary ( const kv3_tree& tree, bool compress, staple::list < uint8_t >& out );

}