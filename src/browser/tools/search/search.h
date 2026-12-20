#pragma once

#include "browser/core/core.h"

namespace browser {

	constexpr int32_t content_chunk = 512;

	constexpr int32_t content_threads = 6;

	constexpr double content_wake = 0.25;

	constexpr int32_t content_reveal_margin = 6;

	uint32_t content_master_run ( void* argument );

	uint32_t content_worker_run ( void* argument );

	int32_t content_line_of ( const staple::list < wchar_t >& text, const staple::list < int32_t >& lines, const wchar_t* query );

}