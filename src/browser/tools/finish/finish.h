#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t finish_pattern_limit = 1024;

	constexpr int32_t finish_mask_limit = 512;

	constexpr int32_t finish_seed_limit = 1000;

	constexpr double finish_drag_interval = 0.12;

	constexpr float finish_scratch_reach = 0.75f;

	constexpr float finish_grime_weight = 0.6f;

	constexpr float finish_metal [ 3 ] = { 0.42f, 0.43f, 0.45f };

	constexpr int32_t finish_wear_count = 5;

	constexpr float finish_wear_edges [ finish_wear_count ] = { 0.07f, 0.15f, 0.38f, 0.45f, 1.0f };

	extern const wchar_t* const finish_wear_names [ finish_wear_count ];

	struct finish_map {

		staple::list < uint8_t > bgra;
		int32_t width = 0;
		int32_t height = 0;

	};

	const wchar_t* finish_wear_name ( float wear );

	bool finish_seeded_style ( int32_t style );

	void finish_seed_place ( int32_t seed, float& offset_x, float& offset_y, float& turn );

	void finish_sample ( const finish_map& map, float u, float v, float* out );

	void finish_numbers ( const wchar_t* text, float* out, int32_t count );

}