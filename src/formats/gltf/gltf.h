#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "staple/text/text.h"
#include "staple/json/json.h"
#include "formats/anim/anim.h"

namespace formats {

	struct gltf_image {

		staple::list < uint8_t > png;

	};

	struct gltf_material {

		staple::text name;
		int32_t color = -1;
		int32_t normal = -1;
		int32_t metal_rough = -1;
		float metal = 0.0f;
		float rough = 1.0f;

	};

	struct gltf_clip {

		staple::text name;
		float fps = 30.0f;
		int32_t frames = 1;
		staple::list < bone_pose > poses;

	};

	struct gltf_input {

		const model_mesh* model = nullptr;
		staple::text name;
		staple::list < int32_t > parts;
		staple::list < int32_t > part_materials;
		staple::list < gltf_material > materials;
		staple::list < gltf_image > images;
		staple::list < gltf_clip > clips;

	};

	struct gltf_view {

		uint64_t offset = 0;
		uint64_t length = 0;
		int32_t target = 0;

	};

	struct gltf_accessor {

		int32_t view = 0;
		uint64_t offset = 0;
		int32_t component = 5126;
		int32_t count = 0;
		const char* type = "SCALAR";
		int32_t width = 1;
		bool bounded = false;
		float low [ 3 ] = { };
		float high [ 3 ] = { };

	};

	struct gltf_summary {

		int32_t meshes = 0;
		int32_t primitives = 0;
		int32_t vertices = 0;
		int32_t nodes = 0;
		int32_t joints = 0;
		int32_t animations = 0;
		int32_t materials = 0;
		int32_t images = 0;
		int32_t accessors = 0;
		uint64_t binary = 0;

	};

	constexpr uint32_t glb_magic = 0x46546C67;

	constexpr uint32_t glb_json = 0x4E4F534A;

	constexpr uint32_t glb_binary = 0x004E4942;

	void gltf_number ( json::writer& out, double value );

	void invert_rigid ( const float* matrix, float* out );

	bool build_glb ( const gltf_input& input, staple::list < uint8_t >& out );

	bool read_glb_summary ( const uint8_t* data, uint64_t size, gltf_summary& out, staple::text& problem );

}