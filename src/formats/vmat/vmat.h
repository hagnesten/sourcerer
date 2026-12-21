#pragma once

#include "formats/kv3/kv3.h"

namespace formats {

	constexpr int32_t material_param_int = 0;

	constexpr int32_t material_param_float = 1;

	constexpr int32_t material_param_vector = 2;

	constexpr int32_t material_param_texture = 3;

	constexpr int32_t material_param_attribute = 4;

	struct material_param {

		int32_t kind = 0;
		staple::text name;
		staple::text value;

	};

	struct material_dynamic {

		staple::text name;
		staple::list < uint8_t > code;

	};

	struct material_info {

		staple::text name;
		staple::text shader;
		staple::list < material_param > params;
		staple::list < material_dynamic > dynamics;

	};

	extern const wchar_t* const material_section_names [ 5 ];

	bool read_material ( const uint8_t* data, uint64_t size, material_info& out );

	void material_vector_text ( const kv3_document& document, int32_t node, staple::writer& out );

}