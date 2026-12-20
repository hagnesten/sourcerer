#pragma once

#include "formats/vmdl/vmdl.h"

namespace formats {

	constexpr int32_t anim_channel_position = 1;

	constexpr int32_t anim_channel_angle = 2;

	struct anim_channel {

		int32_t kind = 0;
		staple::list < int32_t > bones;

	};

	struct anim_segment {

		int32_t channel = 0;
		staple::list < uint8_t > container;

	};

	struct anim_block {

		int32_t start = 0;
		int32_t end = 0;
		staple::list < int32_t > segments;

	};

	struct anim_clip {

		staple::text name;
		float fps = 30.0f;
		int32_t frames = 1;
		bool looping = false;
		bool delta = false;
		staple::list < anim_block > blocks;

	};

	struct anim_set {

		staple::list < staple::text > decoders;
		staple::list < anim_channel > channels;
		staple::list < anim_segment > segments;
		staple::list < anim_clip > clips;

	};

	struct bone_pose {

		float position [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	};

	bool load_animations ( const uint8_t* data, uint64_t size, const model_mesh& model, anim_set& out );

	void read_packed_quaternion ( const uint8_t* bytes, float* out );

	float read_float_bits ( const uint8_t* bytes );

	void sample_clip ( const anim_set& set, const anim_clip& clip, int32_t frame, const model_mesh& model, staple::list < bone_pose >& pose );

	void blend_poses ( const staple::list < bone_pose >& from, const staple::list < bone_pose >& to, float amount, staple::list < bone_pose >& out );

	void pose_matrices ( const model_mesh& model, const staple::list < bone_pose >& pose, staple::list < float >& world );

	void skin_vertices ( const model_mesh& model, const staple::list < float >& world, staple::list < float >& packed );

}