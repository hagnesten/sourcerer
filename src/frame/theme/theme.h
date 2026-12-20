#pragma once

#include "optics/colors/colors.h"
#include "frame/link/api.h"

namespace frame {

	constexpr int32_t tone_count = static_cast < int32_t > ( link::tone::COUNT );

	struct palette {

		optics::color tones [ tone_count ];

	};

	palette palette_from ( const uint32_t* hexes, const float* alphas );

	palette dark_palette ( );

	palette light_palette ( );

}