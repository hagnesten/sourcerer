#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr float showroom_floor_reach = 2.5f;

	constexpr int32_t showroom_shot_count = 4;

	constexpr int32_t showroom_shot_sizes [ showroom_shot_count ] [ 2 ] = { { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 }, { 2048, 2048 } };

	extern const wchar_t* const showroom_shot_names [ showroom_shot_count ];

	void showroom_unpremultiply ( staple::list < uint8_t >& bgra );

}