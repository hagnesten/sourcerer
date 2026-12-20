#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t sticker_match_limit = 8;

	constexpr int32_t sticker_texture_limit = 512;

	constexpr int32_t sticker_base_limit = 2048;

	constexpr float sticker_size_factor = 1.0f;

	constexpr float sticker_space_origin = 0.5f;

	constexpr float sticker_edge_slack = 0.01f;

	constexpr float sticker_alpha_reach = 48.0f;

	struct sticker_image {

		staple::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;

	};

	constexpr int32_t sticker_effect_none = 0;

	constexpr int32_t sticker_effect_holo = 1;

	constexpr int32_t sticker_effect_foil = 2;

	constexpr float sticker_effect_split = 0.5f;

	constexpr float sticker_effect_span = 0.45f;

	constexpr int32_t sticker_holo_steps = 8;

	struct sticker_look {

		staple::writer color;
		staple::writer mask;
		staple::writer spectrum;
		int32_t effect = sticker_effect_none;

	};

	struct sticker_frame {

		float center [ 2 ] = { };
		float span [ 2 ] = { 1.0f, 1.0f };
		float sine = 0.0f;
		float cosine = 1.0f;

	};

	void sticker_sample ( const sticker_image& image, float u, float v, float* out );

	void sticker_place ( const stage::sticker_slot& slot, const sticker_image& image, sticker_frame& out );

	bool sticker_lookup ( const sticker_frame& frame, float u, float v, float* place );

	void sticker_material_path ( const wchar_t* material, staple::writer& out );

	bool sticker_texture ( const uint8_t* data, uint64_t size, staple::writer& out );

	bool sticker_read_look ( const uint8_t* data, uint64_t size, sticker_look& out );

}