#pragma once

#include "frame/studio/studio.h"
#include "frame/toolkit/kit.h"

namespace frame {

	struct capture_run {

		studio* app = nullptr;
		optics::gpu* device = nullptr;
		double clock = 0.0;
		int32_t shots = 0;
		int32_t failures = 0;

	};

	int32_t run_capture ( const wchar_t* script_path, const wchar_t* single_shot );

	void capture_frames ( capture_run& run, int32_t count );

	bool capture_shot ( capture_run& run, const wchar_t* path );

	void capture_line ( capture_run& run, const wchar_t* line );

	void capture_click ( capture_run& run, float x, float y, bool twice );

	const wchar_t* capture_rest ( link::words& parts );

}