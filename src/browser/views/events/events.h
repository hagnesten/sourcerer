#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr float events_wide_width = 760.0f;

	constexpr float events_list_share = 0.4f;

	constexpr float events_list_min = 260.0f;

	constexpr float events_list_max = 440.0f;

	constexpr float events_stack_share = 0.42f;

	constexpr float events_wave_share = 0.3f;

	constexpr float events_wave_min = 96.0f;

	constexpr float events_wave_max = 170.0f;

	enum class event_row : int32_t {

		PARAMETER,
		HEADER,
		SOUND,
		LAYER,
		BASE,
		VOICE,
		NOTE,

	};

	void event_range_text ( staple::writer& out, float value, float low, float high, bool ranged, const wchar_t* unit );

}