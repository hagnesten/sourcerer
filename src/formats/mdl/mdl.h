#pragma once

#include "formats/vmdl/vmdl.h"
#include "formats/vvd/vvd.h"
#include "formats/vtx/vtx.h"

namespace formats {

	constexpr uint32_t mdl_signature = 0x54534449;

	constexpr int32_t mdl_version_low = 44;

	constexpr int32_t mdl_version_high = 49;

	constexpr uint64_t mdl_header_bytes = 408;

	constexpr uint64_t mdl_bone_bytes = 216;

	constexpr uint64_t mdl_texture_bytes = 64;

	constexpr uint64_t mdl_body_part_bytes = 16;

	constexpr uint64_t mdl_model_bytes = 148;

	constexpr uint64_t mdl_mesh_bytes = 116;

	constexpr int32_t mdl_group_limit = 64;

	struct studio_info {

		int32_t version = 0;
		staple::text name;
		staple::list < staple::text > textures;
		staple::list < staple::text > search_paths;
		staple::list < int32_t > skins;
		int32_t skin_refs = 0;
		int32_t skin_families = 0;
		staple::list < int32_t > part_refs;
		int32_t body_parts = 0;
		int32_t models = 0;
		int32_t meshes = 0;

	};

	bool mdl_string ( const uint8_t* data, uint64_t size, uint64_t at, staple::text& out );

	bool read_mdl_info ( const uint8_t* data, uint64_t size, studio_info& out );

	void read_mdl_bones ( const uint8_t* data, uint64_t size, model_mesh& out );

	bool load_studio_model ( const uint8_t* mdl, uint64_t mdl_size, const uint8_t* vvd, uint64_t vvd_size, const uint8_t* vtx, uint64_t vtx_size, model_mesh& out, studio_info& info, staple::text& problem );

	void studio_material_candidates ( const studio_info& info, int32_t texture, staple::list < staple::text >& out );

	void studio_set_materials ( model_mesh& mesh, const studio_info& info, const staple::list < staple::text >& resolved );

	void studio_sibling_paths ( const wchar_t* mdl_path, staple::text& vvd, staple::list < staple::text >& vtx );

}