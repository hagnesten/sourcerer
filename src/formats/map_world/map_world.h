#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "staple/text/text.h"
#include "staple/writer/writer.h"
#include "formats/kv3/kv3.h"

namespace formats {

	enum class map_object_kind : int32_t {

		WORLD,
		AGGREGATE,
		OVERLAY,
		ENTITY,

	};

	struct map_object {

		staple::text model;
		staple::text label;
		map_object_kind kind = map_object_kind::WORLD;
		float transform [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
		staple::list < int32_t > draw_calls;
		staple::list < int32_t > fragments;
		staple::list < float > fragment_transforms;
		float tint [ 3 ] = { 1.0f, 1.0f, 1.0f };
		int32_t skin = 0;

	};

	struct map_world {

		staple::list < staple::text > nodes;
		staple::list < staple::text > lumps;
		staple::list < map_object > objects;
		staple::text sky;
		staple::text name;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		int32_t entities = 0;

	};

	constexpr int32_t map_entity_class_count = 10;

	extern const wchar_t* const map_entity_classes [ map_entity_class_count ];

	bool read_map_world ( const uint8_t* data, uint64_t size, map_world& out );

	bool read_map_node ( const uint8_t* data, uint64_t size, map_world& out );

	bool read_map_entities ( const uint8_t* data, uint64_t size, map_world& out, staple::list < staple::text >& children );

	bool read_resource_data ( const uint8_t* data, uint64_t size, kv3_document& out );

	bool kv3_vector ( const kv3_document& document, int32_t node, const wchar_t* key, float* out, int32_t count );

	void angle_matrix ( const float* angles, const float* scales, const float* origin, float* out );

	void apply_transform ( const float* transform, const float* point, float* out );

	void rotate_vector ( const float* transform, const float* vector, float* out );

	bool map_entity_shown ( const wchar_t* classname );

	void resource_path ( const wchar_t* path, staple::writer& out );

}