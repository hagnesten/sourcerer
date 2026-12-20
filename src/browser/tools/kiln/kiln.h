#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr const wchar_t* kiln_default_tail = L"\\Documents\\code\\kiln\\build\\release\\windows\\Kiln.exe";

	constexpr int32_t kiln_path_room = 600;

	bool kiln_default_path ( staple::writer& out );

}