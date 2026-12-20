#include "formats/map_scene/map_scene.h"
#include "formats/vvd/vvd.h"
#include "staple/math/math.h"
#include "staple/strings/strings.h"

const wchar_t* formats::map_entity_value ( const map_entity& entity, const wchar_t* key ) {

	for ( const map_pair& pair : entity.pairs ) {

		if ( !staple::compare_folded ( pair.key.get ( ), key ) )
			return pair.value.get ( );

	}

	return nullptr;

}

void formats::map_source_matrix ( const float* angles, float* rows ) {

	float sp = 0.0f;
	float cp = 1.0f;
	float sy = 0.0f;
	float cy = 1.0f;
	float sr = 0.0f;
	float cr = 1.0f;

	math::sin_cos ( math::radians ( angles [ 0 ] ), sp, cp );
	math::sin_cos ( math::radians ( angles [ 1 ] ), sy, cy );
	math::sin_cos ( math::radians ( angles [ 2 ] ), sr, cr );

	rows [ 0 ] = cp * cy;
	rows [ 3 ] = cp * sy;
	rows [ 6 ] = -sp;
	rows [ 1 ] = sr * sp * cy - cr * sy;
	rows [ 4 ] = sr * sp * sy + cr * cy;
	rows [ 7 ] = sr * cp;
	rows [ 2 ] = cr * sp * cy + sr * sy;
	rows [ 5 ] = cr * sp * sy - sr * cy;
	rows [ 8 ] = cr * cp;

}

void formats::map_prop_matrix ( map_prop& prop ) {

	float rows [ 9 ];
	const float bases [ 3 ] [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f } };

	map_source_matrix ( prop.angles, rows );

	for ( int32_t k = 0; k < 3; k++ ) {

		float world [ 3 ];

		for ( int32_t i = 0; i < 3; i++ )
			world [ i ] = rows [ i * 3 ] * bases [ k ] [ 0 ] + rows [ i * 3 + 1 ] * bases [ k ] [ 1 ] + rows [ i * 3 + 2 ] * bases [ k ] [ 2 ];

		prop.matrix [ k * 4 ] = world [ 0 ] * prop.scale;
		prop.matrix [ k * 4 + 1 ] = world [ 2 ] * prop.scale;
		prop.matrix [ k * 4 + 2 ] = -world [ 1 ] * prop.scale;
		prop.matrix [ k * 4 + 3 ] = 0.0f;

	}

	source_to_view ( prop.position, prop.matrix + 12 );
	prop.matrix [ 15 ] = 1.0f;

}

void formats::map_mesh_bounds ( map_mesh& mesh ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		mesh.low [ k ] = 1e30f;
		mesh.high [ k ] = -1e30f;

	}

	for ( const map_vertex& vertex : mesh.vertices ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			mesh.low [ k ] = vertex.position [ k ] < mesh.low [ k ] ? vertex.position [ k ] : mesh.low [ k ];
			mesh.high [ k ] = vertex.position [ k ] > mesh.high [ k ] ? vertex.position [ k ] : mesh.high [ k ];

		}

	}

}

void formats::map_scene_bounds ( map_scene& scene ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		scene.low [ k ] = 1e30f;
		scene.high [ k ] = -1e30f;

	}

	for ( map_mesh& mesh : scene.meshes ) {

		map_mesh_bounds ( mesh );

		if ( mesh.model != 0 || mesh.vertices.empty ( ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			scene.low [ k ] = mesh.low [ k ] < scene.low [ k ] ? mesh.low [ k ] : scene.low [ k ];
			scene.high [ k ] = mesh.high [ k ] > scene.high [ k ] ? mesh.high [ k ] : scene.high [ k ];

		}

	}

	if ( scene.low [ 0 ] > scene.high [ 0 ] ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			scene.low [ k ] = -1.0f;
			scene.high [ k ] = 1.0f;

		}

	}

}

int32_t formats::map_scene_triangles ( const map_scene& scene ) {

	int32_t total = 0;

	for ( const map_mesh& mesh : scene.meshes )
		total += mesh.indices.count ( ) / 3;

	return total;

}

void formats::map_scene_model ( const map_scene& scene, model_mesh& out ) {

	out = model_mesh ( );
	out.name.set ( scene.name.get ( ) );
	out.mesh_groups.push ( staple::text ( L"World" ) );
	out.mesh_groups.push ( staple::text ( L"Brush entities" ) );
	out.default_groups = 3;

	for ( const map_mesh& mesh : scene.meshes ) {

		uint32_t base = static_cast < uint32_t > ( out.vertices.count ( ) );
		model_part& part = out.parts.emplace ( );

		part.first_index = static_cast < uint32_t > ( out.indices.count ( ) );
		part.material.set ( mesh.material.get ( ) );
		part.mesh = out.mesh_names.count ( );
		part.group_mask = mesh.model == 0 ? 1 : 2;
		out.mesh_names.push ( mesh.material );

		for ( const map_vertex& vertex : mesh.vertices ) {

			model_vertex& made = out.vertices.emplace ( );

			for ( int32_t k = 0; k < 3; k++ ) {

				made.position [ k ] = vertex.position [ k ];
				made.normal [ k ] = vertex.normal [ k ];

			}

			made.uv [ 0 ] = vertex.uv [ 0 ];
			made.uv [ 1 ] = vertex.uv [ 1 ];
			made.weights [ 0 ] = 1.0f;

		}

		for ( uint32_t index : mesh.indices )
			out.indices.push ( base + index );

		part.index_count = static_cast < uint32_t > ( out.indices.count ( ) ) - part.first_index;

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		out.low [ k ] = scene.low [ k ];
		out.high [ k ] = scene.high [ k ];

	}

}