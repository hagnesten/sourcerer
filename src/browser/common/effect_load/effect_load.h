#pragma once

#include "browser/common/stage/stage.h"
#include "formats/particles/particles.h"

namespace stage {

	bool load_effect ( const uint8_t* data, uint64_t size, const wchar_t* path, texture_source& source, formats::particle_scene& out );

	bool load_effect_path ( const wchar_t* path, texture_source& source, formats::particle_scene& out );

}