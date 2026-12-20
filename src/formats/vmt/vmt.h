#pragma once

#include "formats/keyvalues/keyvalues.h"
#include "formats/vmat/vmat.h"

namespace formats {

	constexpr int32_t vmt_patch_depth = 4;

	constexpr int32_t vmt_texture_key_count = 22;

	extern const wchar_t* const vmt_texture_keys [ vmt_texture_key_count ];

	struct vmt_param {

		staple::text key;
		staple::text value;

	};

	struct vmt_material {

		staple::text shader;
		staple::text include;
		staple::list < vmt_param > params;
		bool patch = false;

	};

	bool parse_vmt ( const uint8_t* data, uint64_t size, vmt_material& out );

	void vmt_collect ( const kv_tree& tree, int32_t block, vmt_material& out );

	void vmt_set ( vmt_material& material, const wchar_t* key, const wchar_t* value );

	void vmt_apply_patch ( vmt_material& base, const vmt_material& patch );

	const wchar_t* vmt_value ( const vmt_material& material, const wchar_t* key );

	bool vmt_flag ( const vmt_material& material, const wchar_t* key );

	bool vmt_is_texture_key ( const wchar_t* key );

	void vmt_file_path ( const wchar_t* value, const wchar_t* folder, const wchar_t* extension, staple::text& out );

	bool vmt_texture ( const vmt_material& material, const wchar_t* key, staple::text& out );

	int32_t vmt_value_kind ( const wchar_t* key, const wchar_t* value );

	void vmt_material_info ( const vmt_material& material, const wchar_t* name, material_info& out );

}