#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "staple/text/text.h"
#include "staple/writer/writer.h"
#include "formats/kv3_edit/kv3_edit.h"

namespace formats {

	constexpr int32_t schema_section_count = 5;

	extern const wchar_t* const schema_section_keys [ schema_section_count ];

	extern const wchar_t* const schema_section_names [ schema_section_count ];

	enum class schema_type : uint8_t {

		RAW,
		BOOL,
		INT,
		FLOAT,
		ENUM,
		STRING,
		RESOURCE,
		VECTOR,
		COLOR,
		FLOAT_INPUT,
		VECTOR_INPUT,
		OBJECT,
		ARRAY,

	};

	enum class schema_category : uint8_t {

		EMIT,
		POSITION,
		VELOCITY,
		LIFETIME,
		SIZE,
		COLOR,
		ROTATION,
		SEQUENCE,
		MOVEMENT,
		CONSTRAINTS,
		CONTROL_POINTS,
		REMAP,
		CHILDREN,
		RENDER,
		OTHER,
		COUNT,

	};

	extern const wchar_t* const schema_category_titles [ static_cast < int32_t > ( schema_category::COUNT ) ];

	struct schema_param {

		staple::text key;
		staple::text label;
		schema_type type = schema_type::RAW;
		int32_t size = 0;
		int32_t count = 0;
		staple::text fallback;
		bool ranged = false;
		double low = 0.0;
		double high = 0.0;
		staple::list < staple::text > options;

	};

	struct schema_class {

		staple::text name;
		staple::text friendly;
		staple::text section;
		schema_category category = schema_category::OTHER;
		int32_t uses = 0;
		staple::text help;
		staple::list < schema_param > params;

	};

	struct particle_schema {

		int32_t systems = 0;
		staple::list < schema_class > classes;

	};

	struct schema_rule {

		const wchar_t* type;
		const wchar_t* keys;

	};

	constexpr int32_t schema_float_rule_count = 9;

	constexpr int32_t schema_map_rule_count = 6;

	constexpr int32_t schema_vector_rule_count = 9;

	extern const schema_rule schema_float_rules [ schema_float_rule_count ];

	extern const schema_rule schema_map_rules [ schema_map_rule_count ];

	extern const schema_rule schema_vector_rules [ schema_vector_rule_count ];

	void schema_friendly ( const wchar_t* name, staple::writer& out );

	void schema_label ( const wchar_t* key, staple::writer& out );

	schema_category schema_category_of ( const wchar_t* name, const wchar_t* section );

	schema_type schema_type_named ( const wchar_t* text, int32_t& size );

	bool schema_parse ( const uint8_t* data, uint64_t size, particle_schema& out );

	void schema_add_help ( const uint8_t* data, uint64_t size, particle_schema& schema );

	const schema_class* schema_find ( const particle_schema& schema, const wchar_t* name );

	const schema_param* schema_find_param ( const schema_class* owner, const wchar_t* key );

	int32_t schema_section_index ( const wchar_t* section );

	bool schema_key_listed ( const wchar_t* keys, const wchar_t* key );

	bool schema_input_visible ( const kv3_tree& tree, int32_t input, const wchar_t* key );

	bool schema_addable ( const schema_param& param );

	int32_t schema_add_value ( kv3_tree& tree, int32_t parent, const schema_param& param );

	void schema_enum_text ( const wchar_t* value, const schema_param* param, staple::writer& out );

}