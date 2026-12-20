#pragma once

#include "frame/studio/studio.h"
#include "optics/commands/commands.h"

struct HWND__;

namespace frame {

	struct window_state {

		HWND__* handle = nullptr;
		optics::gpu* device = nullptr;
		optics::output target;
		studio* app = nullptr;
		bool tracking = false;
		bool minimized = false;
		int64_t saved_style = 0;
		int32_t saved_rect [ 4 ] = { };
		bool saved_zoomed = false;

	};

	extern window_state desk;

	bool open_window ( );

	int32_t run_loop ( );

	int64_t __stdcall window_procedure ( HWND__* handle, uint32_t message, uint64_t wide, int64_t narrow );

	void present_frame ( );

	void apply_wish ( wish value );

	void set_fullscreen ( bool wanted );

	float window_scale ( );

	void sync_size ( );

	void pick_file ( wish kind );

	void update_cursor ( );

	void recover_device ( );

	int64_t edge_hit ( int32_t x, int32_t y );

}