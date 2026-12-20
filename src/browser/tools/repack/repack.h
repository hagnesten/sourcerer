#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t repack_whole_files = 20000;

	constexpr uint64_t repack_whole_bytes = 4294967296ull;

	void archive_stem ( const wchar_t* path, staple::writer& out );

}