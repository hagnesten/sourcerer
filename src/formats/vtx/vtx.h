#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"

namespace formats {

	constexpr int32_t vtx_version = 7;

	constexpr uint64_t vtx_header_bytes = 36;

	constexpr uint64_t vtx_vertex_bytes = 9;

	constexpr uint64_t vtx_mesh_bytes = 9;

	constexpr uint64_t vtx_group_bytes = 25;

	constexpr uint64_t vtx_group_bytes_topology = 33;

	constexpr uint64_t vtx_strip_bytes = 27;

	constexpr uint64_t vtx_strip_bytes_topology = 35;

	constexpr uint32_t vtx_strip_list = 1;

	constexpr uint32_t vtx_strip_strip = 2;

	constexpr int32_t vtx_lod_limit = 8;

	struct vtx_file {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		int32_t lods = 0;
		int32_t body_parts = 0;
		uint64_t group_bytes = vtx_group_bytes;
		uint64_t strip_bytes = vtx_strip_bytes;

	};

	bool open_vtx ( const uint8_t* data, uint64_t size, int32_t studio_version, vtx_file& out );

	uint64_t vtx_mesh_at ( const vtx_file& file, int32_t body, int32_t model, int32_t lod, int32_t mesh, int32_t& lods, int32_t& meshes );

	bool vtx_mesh_triangles ( const vtx_file& file, uint64_t mesh, staple::list < uint32_t >& out );

	bool vtx_groups_fit ( const vtx_file& file, uint64_t mesh );

}