#pragma once

#include "frame/studio/studio.h"

namespace frame {

	constexpr float window_button_width = 46.0f;

	constexpr float log_row_height = 18.0f;

	uint32_t note_glyph ( link::note kind );

	link::tone note_tone ( link::note kind );

}