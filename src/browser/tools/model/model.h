#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t assets_skin_limit = 4000;

	constexpr int32_t assets_model_texture_limit = 2048;

	constexpr int32_t assets_map_texture_limit = 512;

	constexpr int32_t assets_model_slot_limit = link::scene_material_slots - 1;

	constexpr int32_t assets_paint_slot = link::scene_material_slots - 1;

	constexpr int32_t assets_stand_in_size = 16384;

}