#pragma once

#include "formats/vmdl/vmdl.h"

namespace formats {

	struct map_vertex {

		float position [ 3 ] = { };
		float normal [ 3 ] = { };
		float uv [ 2 ] = { };
		float alpha = 1.0f;

	};

	struct map_mesh {

		staple::text material;
		staple::list < map_vertex > vertices;
		staple::list < uint32_t > indices;
		int32_t model = 0;
		bool displacement = false;
		uint32_t surface_flags = 0;
		float low [ 3 ] = { };
		float high [ 3 ] = { };

	};

	struct map_prop {

		staple::text model;
		float position [ 3 ] = { };
		float angles [ 3 ] = { };
		float scale = 1.0f;
		int32_t skin = 0;
		uint32_t flags = 0;
		float fade_min = 0.0f;
		float fade_max = 0.0f;
		float matrix [ 16 ] = { };
		bool from_entity = false;

	};

	struct map_pair {

		staple::text key;
		staple::text value;

	};

	struct map_entity {

		staple::list < map_pair > pairs;

	};

	struct map_scene {

		staple::text name;
		int32_t version = 0;
		staple::list < map_mesh > meshes;
		staple::list < map_prop > props;
		staple::list < map_entity > entities;
		staple::text sky;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		int32_t brush_faces = 0;
		int32_t displacements = 0;
		int32_t sky_faces = 0;
		int32_t skipped_faces = 0;
		int32_t static_props = 0;
		int32_t static_prop_version = 0;

	};

	const wchar_t* map_entity_value ( const map_entity& entity, const wchar_t* key );

	void map_source_matrix ( const float* angles, float* rows );

	void map_prop_matrix ( map_prop& prop );

	void map_mesh_bounds ( map_mesh& mesh );

	void map_scene_bounds ( map_scene& scene );

	int32_t map_scene_triangles ( const map_scene& scene );

	void map_scene_model ( const map_scene& scene, model_mesh& out );

}