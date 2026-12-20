#include "browser/tools/charms/charms.h"
#include "formats/vmdl/vmdl.h"
#include "staple/strings/strings.h"

void browser::charm_attachment_matrix ( const formats::model_attachment& attachment, const float* bone_world, float* out ) {

	float position [ 3 ] = { attachment.offset [ 0 ], attachment.offset [ 2 ], -attachment.offset [ 1 ] };
	float rotation [ 4 ] = { attachment.rotation [ 0 ], attachment.rotation [ 2 ], -attachment.rotation [ 1 ], attachment.rotation [ 3 ] };
	float local [ 16 ];

	formats::quaternion_matrix ( rotation, position, local );

	for ( int32_t row = 0; row < 4; row++ ) {

		for ( int32_t column = 0; column < 4; column++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < 4; k++ )
				sum += local [ row * 4 + k ] * bone_world [ k * 4 + column ];

			out [ row * 4 + column ] = sum;

		}

	}

}

bool browser::browser::assets_charm_point ( float* point, int32_t& bone ) {

	bool legacy = false;

	for ( int32_t g = 0; g < assets_model.mesh_groups.count ( ) && g < 64; g++ )
		if ( ( assets_model_groups >> g ) & 1ull )
			legacy = legacy || staple::contains_folded ( assets_model.mesh_groups [ static_cast < size_t > ( g ) ].get ( ), L"legacy" );

	const formats::model_attachment* found = nullptr;

	for ( const formats::model_attachment& item : assets_model.attachments ) {

		if ( staple::same_text ( item.name.get ( ), legacy ? L"keychain_legacy" : L"keychain" ) )
			found = &item;
		else if ( !found && staple::same_text ( item.name.get ( ), L"keychain" ) )
			found = &item;

	}

	if ( !found )
		return false;

	float identity [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
	const float* world = identity;
	float placed [ 16 ];

	bone = -1;

	for ( int32_t b = 0; b < assets_model.bones.count ( ); b++ ) {

		if ( !staple::same_text ( assets_model.bones [ static_cast < size_t > ( b ) ].name.get ( ), found->bone.get ( ) ) )
			continue;

		bone = b;
		world = assets_model.bones [ static_cast < size_t > ( b ) ].world;

		break;

	}

	charm_attachment_matrix ( *found, world, placed );

	for ( int32_t k = 0; k < 3; k++ )
		point [ k ] = placed [ 12 + k ];

	return true;

}

void browser::browser::assets_attach_charm ( ) {

	if ( assets_charm_part_start >= 0 ) {

		assets_model.parts.resize ( static_cast < size_t > ( assets_charm_part_start ) );
		assets_model.indices.resize ( static_cast < size_t > ( assets_charm_index_start ) );
		assets_model.vertices.resize ( static_cast < size_t > ( assets_charm_vertex_start ) );

		for ( staple::list < float >& values : assets_model.uv_sets )
			if ( values.count ( ) > assets_charm_vertex_start * 2 )
				values.resize ( static_cast < size_t > ( assets_charm_vertex_start ) * 2 );

		assets_charm_part_start = -1;
		assets_charm_index_start = -1;
		assets_charm_vertex_start = -1;

	}

	assets_model_revision++;
	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;

	if ( assets_charm_choice < 0 || assets_charm_choice >= assets_catalog.charms.count ( ) )
		return;

	float point [ 3 ] = { };
	int32_t bone = -1;
	staple::list < uint8_t > bytes;
	formats::model_mesh charm;
	staple::text problem;
	const wchar_t* model = assets_catalog.charms [ static_cast < size_t > ( assets_charm_choice ) ].model.get ( );

	if ( !assets_charm_point ( point, bone ) || !assets_read_any ( staple::writer ( ).add ( model ).add ( staple::ends_with_folded ( model, L"_c" ) ? L"" : L"_c" ).text ( ), bytes ) )
		return;

	if ( !formats::load_vmdl ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), charm, problem ) )
		return;

	int32_t vertex_start = assets_model.vertices.count ( );

	assets_charm_vertex_start = vertex_start;
	assets_charm_index_start = assets_model.indices.count ( );
	assets_charm_part_start = assets_model.parts.count ( );

	for ( const formats::model_vertex& source : charm.vertices ) {

		formats::model_vertex& made = assets_model.vertices.emplace ( );

		made = source;

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] += point [ k ];

		for ( int32_t k = 0; k < 4; k++ ) {

			made.bones [ k ] = static_cast < uint16_t > ( bone >= 0 ? bone : 0 );
			made.weights [ k ] = k == 0 ? 1.0f : 0.0f;

		}

	}

	for ( staple::list < float >& values : assets_model.uv_sets )
		if ( !values.empty ( ) )
			values.resize ( static_cast < size_t > ( assets_model.vertices.count ( ) ) * 2 );

	for ( const formats::model_part& source : charm.parts ) {

		if ( !( source.lod_mask & 1u ) || !( source.group_mask & charm.default_groups ) )
			continue;

		formats::model_part& made = assets_model.parts.emplace ( );

		made.material = source.material;
		made.mesh = source.mesh;
		made.lod_mask = ~0u;
		made.group_mask = ~0ull;
		made.first_index = static_cast < uint32_t > ( assets_model.indices.count ( ) );

		for ( uint32_t i = source.first_index; i < source.first_index + source.index_count && i < static_cast < uint32_t > ( charm.indices.count ( ) ); i++ )
			assets_model.indices.push ( charm.indices [ i ] + static_cast < uint32_t > ( vertex_start ) );

		made.index_count = static_cast < uint32_t > ( assets_model.indices.count ( ) ) - made.first_index;

	}

	assets_vertices = assets_model.vertices.count ( );
	assets_faces = assets_model.indices.count ( ) / 3;

}