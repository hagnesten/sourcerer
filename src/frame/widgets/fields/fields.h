#pragma once

#include "frame/studio/studio.h"

namespace frame {

	constexpr int32_t field_room = 255;

	constexpr double field_caret_hold = 0.6;

	constexpr double field_caret_blink = 0.53;

	constexpr double field_caret_rest = 30.0;

	constexpr double field_double_click = 0.4;

	constexpr float field_drag_start = 3.0f;

	bool word_character ( wchar_t value );

}