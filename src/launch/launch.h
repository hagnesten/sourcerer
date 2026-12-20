#pragma once

#include "staple/types/types.h"

namespace launch {

	bool has_flag ( const wchar_t* name );

	const wchar_t* first_path ( );

	void write_out ( const wchar_t* path, const wchar_t* text );

	int32_t run_self_test ( );

	int32_t run_window ( );

}