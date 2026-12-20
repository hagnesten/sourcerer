#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "staple/text/text.h"
#include "formats/kv3/kv3.h"

namespace formats {

	constexpr float nm_quaternion_low = -0.70710678118f;

	constexpr float nm_quaternion_range = 1.41421356237f;

	constexpr int32_t nm_part_depth = 4;

	struct nm_pose {

		float position [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float scale = 1.0f;

	};

	struct nm_track {

		float start [ 4 ] = { };
		float length [ 4 ] = { };
		float constant [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		bool rotation_static = true;
		bool translation_static = true;
		bool scale_static = true;
		int32_t offset = 0;

	};

	struct nm_part {

		staple::text skeleton;
		int32_t frames = 0;
		float duration = 0.0f;
		int32_t parent = -1;
		staple::list < uint16_t > data;
		staple::list < int32_t > offsets;
		staple::list < nm_track > tracks;
		staple::list < nm_pose > root;

	};

	struct nm_clip {

		staple::list < nm_part > parts;

	};

	struct nm_skeleton {

		staple::list < staple::text > bones;
		staple::list < int32_t > parents;
		staple::list < nm_pose > reference;

	};

	void nm_read_pose ( const kv3_document& document, int32_t node, nm_pose& out );

	void nm_read_part ( const kv3_document& document, int32_t node, int32_t parent, int32_t depth, nm_clip& out );

	bool read_nm_clip ( const uint8_t* data, uint64_t size, nm_clip& out );

	bool read_nm_skeleton ( const uint8_t* data, uint64_t size, nm_skeleton& out );

	void decode_nm_rotation ( uint16_t a, uint16_t b, uint16_t c, float* out );

	void sample_nm_part ( const nm_part& part, int32_t frame, staple::list < nm_pose >& out );

	void blend_nm_poses ( const staple::list < nm_pose >& from, const staple::list < nm_pose >& to, float amount, staple::list < nm_pose >& out );

}