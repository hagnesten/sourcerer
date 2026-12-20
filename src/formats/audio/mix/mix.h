#pragma once

#include "staple/types/types.h"
#include "staple/list/list.h"
#include "formats/audio/wave/wave.h"

namespace formats {

	constexpr int32_t mix_rate = 44100;

	constexpr double mix_seconds_limit = 240.0;

	struct sound_layer {

		const sound_pcm* sound = nullptr;
		float gain = 1.0f;
		float pitch = 1.0f;
		float delay = 0.0f;

	};

	int64_t layer_frames ( const sound_layer& layer, int32_t rate );

	bool mix_sound_layers ( const staple::list < sound_layer >& layers, int32_t rate, sound_pcm& out, float& peak );

}