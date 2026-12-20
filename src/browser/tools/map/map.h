#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t map_lump_limit = 64;

	constexpr int32_t map_model_limit = 20000;

	constexpr float map_far_reach = 3.0f;

	constexpr int32_t map_sky_faces = 6;

	constexpr int32_t map_sky_top = 4;

	constexpr int32_t map_sky_bottom = 5;

	bool map_tool_material ( const wchar_t* material );

	void map_place_vertex ( const formats::model_vertex& from, const float* transform, formats::model_vertex& out );

	bool map_ray_triangle ( const float* origin, const float* direction, const float* a, const float* b, const float* c, float& distance );

	bool map_companion_path ( const wchar_t* archive_path, staple::writer& out );

}