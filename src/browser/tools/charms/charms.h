#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t charm_match_limit = 8;

	constexpr float charm_gravity = 386.0f;

	constexpr float charm_length = 1.2f;

	constexpr float charm_damping = 3.5f;

	constexpr float charm_step = 1.0f / 240.0f;

	constexpr float charm_push_limit = 4000.0f;

	constexpr float charm_rest = 0.0005f;

	constexpr int32_t charm_strip_samples = 24;

	constexpr float charm_pick_reach = 0.08f;

	constexpr float charm_near_bias = 0.05f;

	void charm_attachment_matrix ( const formats::model_attachment& attachment, const float* bone_world, float* out );

}