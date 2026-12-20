#pragma once

#include "browser/core/core.h"
#include "formats/map_scene/map_scene.h"

namespace browser {

	constexpr int32_t source_map_prop_limit = 8000;

	constexpr int32_t source_sky_faces = 4;

	extern const wchar_t* const source_sky_sides [ source_sky_faces ];

	constexpr float source_sky_scale = 16.0f;

	constexpr float source_sky_rise = 1024.0f;

	constexpr float source_sky_below = 256.0f;

	constexpr float source_frame_reach = 1500.0f;

	constexpr float source_frame_rise = 512.0f;

	constexpr float source_sky_above = 2048.0f;

	void source_place_vertex ( const formats::model_vertex& from, const float* matrix, formats::model_vertex& out );

	int32_t source_root ( staple::list < int32_t >& parent, int32_t at );

	bool source_sky_region ( const formats::map_scene& scene, const formats::model_mesh& world, float* origin, float& scale, staple::list < uint8_t >& sky, float* main_low, float* main_high );

	bool source_inside ( const float* point, const float* low, const float* high );

	void source_sky_place ( float* position, const float* origin, float scale );

}