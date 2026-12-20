#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t charm_match_limit = 8;

	void charm_attachment_matrix ( const formats::model_attachment& attachment, const float* bone_world, float* out );

}