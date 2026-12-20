#include "formats/map_world/map_world.h"
#include "formats/source2/source2.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

const wchar_t* const formats::map_entity_classes [ map_entity_class_count ] = { L"prop_", L"func_brush", L"func_door", L"func_breakable", L"func_movelinear", L"func_rotating", L"func_wall", L"func_illusionary", L"func_physbox", L"item_" };

bool formats::read_resource_data ( const uint8_t* data, uint64_t size, kv3_document& out ) {

	uint64_t offset = 0;
	uint64_t length = 0;

	out = kv3_document ( );

	return find_resource_block ( data, size, "DATA", offset, length ) && parse_kv3 ( data + offset, length, out );

}

void formats::resource_path ( const wchar_t* path, staple::writer& out ) {

	for ( const wchar_t* at = path ? path : L""; *at; at++ )
		out.add ( *at == L'\\' ? L'/' : *at );

	if ( !staple::ends_with_folded ( out.text ( ), L"_c" ) )
		out.add ( L"_c" );

}

bool formats::kv3_vector ( const kv3_document& document, int32_t node, const wchar_t* key, float* out, int32_t count ) {

	int32_t child = key ? kv3_child ( document, node, key ) : node;

	if ( child < 0 )
		return false;

	const kv3_node& item = document.nodes [ static_cast < size_t > ( child ) ];

	if ( item.kind == kv3_kind::ARRAY ) {

		for ( int32_t i = 0; i < count && i < item.count; i++ )
			out [ i ] = static_cast < float > ( kv3_real ( document, kv3_element ( document, child, i ), nullptr, 0.0 ) );

		return item.count >= count;

	}

	if ( item.kind == kv3_kind::REAL || item.kind == kv3_kind::INTEGER ) {

		for ( int32_t i = 0; i < count; i++ )
			out [ i ] = static_cast < float > ( kv3_real ( document, child, nullptr, 0.0 ) );

		return true;

	}

	const wchar_t* text = kv3_string ( document, child, nullptr );
	int32_t read = 0;

	while ( *text && read < count ) {

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;
		double value = 0.0;

		while ( *text == L' ' || *text == L',' || *text == L'\t' )
			text++;

		while ( *text && *text != L' ' && *text != L',' && *text != L'\t' && n < 47 )
			piece [ n++ ] = *text++;

		if ( n && staple::parse_real ( piece, value ) )
			out [ read++ ] = static_cast < float > ( value );

	}

	return read == count;

}

void formats::angle_matrix ( const float* angles, const float* scales, const float* origin, float* out ) {

	float sp = 0.0f;
	float cp = 1.0f;
	float sy = 0.0f;
	float cy = 1.0f;
	float sr = 0.0f;
	float cr = 1.0f;
	float degrees = 3.14159265358979f / 180.0f;

	math::sin_cos ( angles [ 0 ] * degrees, sp, cp );
	math::sin_cos ( angles [ 1 ] * degrees, sy, cy );
	math::sin_cos ( angles [ 2 ] * degrees, sr, cr );

	float m [ 3 ] [ 3 ] = {
		{ cp * cy, sr * sp * cy - cr * sy, cr * sp * cy + sr * sy },
		{ cp * sy, sr * sp * sy + cr * cy, cr * sp * sy - sr * cy },
		{ -sp, sr * cp, cr * cp },
	};

	for ( int32_t r = 0; r < 3; r++ ) {

		for ( int32_t c = 0; c < 3; c++ )
			out [ r * 4 + c ] = m [ r ] [ c ] * scales [ c ];

		out [ r * 4 + 3 ] = origin [ r ];

	}

}

void formats::apply_transform ( const float* transform, const float* point, float* out ) {

	for ( int32_t r = 0; r < 3; r++ )
		out [ r ] = transform [ r * 4 ] * point [ 0 ] + transform [ r * 4 + 1 ] * point [ 1 ] + transform [ r * 4 + 2 ] * point [ 2 ] + transform [ r * 4 + 3 ];

}

void formats::rotate_vector ( const float* transform, const float* vector, float* out ) {

	for ( int32_t r = 0; r < 3; r++ )
		out [ r ] = transform [ r * 4 ] * vector [ 0 ] + transform [ r * 4 + 1 ] * vector [ 1 ] + transform [ r * 4 + 2 ] * vector [ 2 ];

}

bool formats::map_entity_shown ( const wchar_t* classname ) {

	for ( const wchar_t* prefix : map_entity_classes )
		if ( staple::find_folded ( classname, prefix ) == 0 )
			return true;

	return false;

}

bool formats::read_map_world ( const uint8_t* data, uint64_t size, map_world& out ) {

	kv3_document document;

	if ( !read_resource_data ( data, size, document ) )
		return false;

	int32_t nodes = kv3_child ( document, 0, L"m_worldNodes" );
	int32_t lumps = kv3_child ( document, 0, L"m_entityLumps" );
	bool bounded = false;

	for ( int32_t i = 0; i < kv3_count ( document, nodes ); i++ ) {

		int32_t node = kv3_element ( document, nodes, i );
		const wchar_t* prefix = kv3_string ( document, node, L"m_worldNodePrefix" );
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		staple::writer path;

		if ( !*prefix )
			continue;

		for ( const wchar_t* at = prefix; *at; at++ )
			path.add ( *at == L'\\' ? L'/' : *at );

		path.add ( L".vwnod_c" );
		out.nodes.push ( staple::text ( path.text ( ) ) );

		if ( kv3_vector ( document, node, L"m_vMinBounds", low, 3 ) && kv3_vector ( document, node, L"m_vMaxBounds", high, 3 ) ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				out.low [ k ] = bounded ? staple::min ( out.low [ k ], low [ k ] ) : low [ k ];
				out.high [ k ] = bounded ? staple::max ( out.high [ k ], high [ k ] ) : high [ k ];

			}

			bounded = true;

		}

	}

	for ( int32_t i = 0; i < kv3_count ( document, lumps ); i++ ) {

		staple::writer path;

		resource_path ( kv3_string ( document, kv3_element ( document, lumps, i ), nullptr ), path );

		if ( path.size ( ) > 2 )
			out.lumps.push ( staple::text ( path.text ( ) ) );

	}

	return !out.nodes.empty ( );

}

bool formats::read_map_node ( const uint8_t* data, uint64_t size, map_world& out ) {

	kv3_document document;

	if ( !read_resource_data ( data, size, document ) )
		return false;

	int32_t scene = kv3_child ( document, 0, L"m_sceneObjects" );
	int32_t aggregates = kv3_child ( document, 0, L"m_aggregateSceneObjects" );

	for ( int32_t i = 0; i < kv3_count ( document, scene ); i++ ) {

		int32_t item = kv3_element ( document, scene, i );
		const wchar_t* model = kv3_string ( document, item, L"m_renderableModel" );
		int32_t rows = kv3_child ( document, item, L"m_vTransform" );

		if ( !*model )
			continue;

		map_object& made = out.objects.emplace ( );

		made.model.set ( model );
		made.kind = staple::same_text ( kv3_string ( document, item, L"m_nObjectTypeFlags" ), L"OBJECT_TYPE_OVERLAY" ) ? map_object_kind::OVERLAY : map_object_kind::WORLD;

		for ( int32_t r = 0; r < 3 && r < kv3_count ( document, rows ); r++ )
			kv3_vector ( document, kv3_element ( document, rows, r ), nullptr, made.transform + r * 4, 4 );

		float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

		if ( kv3_vector ( document, item, L"m_vTintColor", tint, 4 ) )
			for ( int32_t k = 0; k < 3; k++ )
				made.tint [ k ] = tint [ k ];

	}

	for ( int32_t i = 0; i < kv3_count ( document, aggregates ); i++ ) {

		int32_t item = kv3_element ( document, aggregates, i );
		const wchar_t* model = kv3_string ( document, item, L"m_renderableModel" );
		int32_t meshes = kv3_child ( document, item, L"m_aggregateMeshes" );
		int32_t fragments = kv3_child ( document, item, L"m_fragmentTransforms" );
		int32_t next_fragment = 0;

		if ( !*model )
			continue;

		map_object& made = out.objects.emplace ( );

		made.model.set ( model );
		made.kind = map_object_kind::AGGREGATE;

		for ( int32_t f = 0; f < kv3_count ( document, fragments ); f++ ) {

			float matrix [ 12 ] = { };

			kv3_vector ( document, kv3_element ( document, fragments, f ), nullptr, matrix, 12 );

			for ( float value : matrix )
				made.fragment_transforms.push ( value );

		}

		for ( int32_t m = 0; m < kv3_count ( document, meshes ); m++ ) {

			int32_t mesh = kv3_element ( document, meshes, m );
			int32_t has = kv3_child ( document, mesh, L"m_bHasTransform" );
			bool transformed = has >= 0 && document.nodes [ static_cast < size_t > ( has ) ].integer != 0;

			made.draw_calls.push ( static_cast < int32_t > ( kv3_integer ( document, mesh, L"m_nDrawCallIndex", m ) ) );
			made.fragments.push ( transformed && next_fragment * 12 < made.fragment_transforms.count ( ) ? next_fragment : -1 );

			if ( transformed )
				next_fragment++;

		}

	}

	return true;

}

bool formats::read_map_entities ( const uint8_t* data, uint64_t size, map_world& out, staple::list < staple::text >& children ) {

	kv3_document document;

	if ( !read_resource_data ( data, size, document ) )
		return false;

	int32_t child_lumps = kv3_child ( document, 0, L"m_childLumps" );
	int32_t entities = kv3_child ( document, 0, L"m_entityKeyValues" );

	for ( int32_t i = 0; i < kv3_count ( document, child_lumps ); i++ ) {

		staple::writer path;

		resource_path ( kv3_string ( document, kv3_element ( document, child_lumps, i ), nullptr ), path );

		if ( path.size ( ) > 2 )
			children.push ( staple::text ( path.text ( ) ) );

	}

	for ( int32_t i = 0; i < kv3_count ( document, entities ); i++ ) {

		int32_t values = kv3_child ( document, kv3_child ( document, kv3_element ( document, entities, i ), L"keyValues3Data" ), L"values" );
		const wchar_t* classname = kv3_string ( document, values, L"classname" );

		if ( values < 0 )
			continue;

		out.entities++;

		if ( staple::same_text ( classname, L"env_sky" ) && out.sky.empty ( ) ) {

			const wchar_t* sky = kv3_string ( document, values, L"skyname" );

			out.sky.set ( *sky ? sky : kv3_string ( document, values, L"skymaterial" ) );

			continue;

		}

		const wchar_t* model = kv3_string ( document, values, L"model" );

		if ( !*model || !staple::ends_with_folded ( model, L".vmdl" ) || !map_entity_shown ( classname ) )
			continue;

		float origin [ 3 ] = { };
		float angles [ 3 ] = { };
		float scales [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float uniform = 1.0f;

		kv3_vector ( document, values, L"origin", origin, 3 );
		kv3_vector ( document, values, L"angles", angles, 3 );

		if ( !kv3_vector ( document, values, L"scales", scales, 3 ) && kv3_vector ( document, values, L"modelscale", &uniform, 1 ) )
			for ( float& scale : scales )
				scale = uniform;

		map_object& made = out.objects.emplace ( );
		const wchar_t* target = kv3_string ( document, values, L"targetname" );

		made.model.set ( model );
		made.label.set ( *target ? target : classname );
		made.kind = map_object_kind::ENTITY;
		made.skin = static_cast < int32_t > ( kv3_integer ( document, values, L"skin", 0 ) );
		angle_matrix ( angles, scales, origin, made.transform );

	}

	return true;

}