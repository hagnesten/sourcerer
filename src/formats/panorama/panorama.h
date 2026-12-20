#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "formats/kv3/kv3.h"
#include "staple/writer/writer.h"

namespace formats {

	enum class source_kind : int32_t {

		NONE,
		LAYOUT,
		STYLE,
		SCRIPT,
		TYPESCRIPT,
		VECTOR,
		KEYVALUES,
		TEXT,

	};

	constexpr int32_t source_text_limit = 64 * 1024 * 1024;

	const wchar_t* source_kind_name ( source_kind kind );

	const wchar_t* source_kind_extension ( source_kind kind );

	void append_utf8 ( const uint8_t* data, uint64_t size, staple::list < wchar_t >& out );

	void append_wide ( const wchar_t* text, staple::list < wchar_t >& out );

	int32_t kv3_child_named ( const kv3_document& document, int32_t node, const wchar_t* key );

	void layout_attribute_value ( const kv3_document& document, int32_t value, staple::list < wchar_t >& out );

	void layout_node ( const kv3_document& document, int32_t node, int32_t depth, staple::list < wchar_t >& out );

	void append_number ( const staple::writer& number, staple::list < wchar_t >& out );

	void kv3_text_scalar ( const kv3_document& document, int32_t node, staple::list < wchar_t >& out );

	void kv3_text ( const kv3_document& document, int32_t node, int32_t depth, staple::list < wchar_t >& out );

	void format_css ( staple::list < wchar_t >& text );

	bool panorama_source ( const uint8_t* data, uint64_t size, const wchar_t* path, source_kind& kind, staple::list < wchar_t >& out );

	bool keyvalues_source ( const uint8_t* data, uint64_t size, staple::list < wchar_t >& out );

}