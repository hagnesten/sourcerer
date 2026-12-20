#pragma once

#include "optics/canvas/canvas.h"
#include "optics/gpu/gpu.h"
#include "frame/link/api.h"
#include "frame/theme/theme.h"
#include "frame/status/status.h"
#include "staple/list/list.h"
#include "staple/text/text.h"

namespace browser {

	class browser;

}

namespace frame {

	class bridge;

	enum class wish : int32_t {

		NONE,
		MINIMIZE,
		MAXIMIZE,
		CLOSE,
		FULLSCREEN,
		WINDOWED,
		OPEN_FILE,
		PICK_FILE,
		PICK_FOLDER,

	};

	enum class zone : int32_t {

		CLIENT,
		CAPTION,
		MINIMIZE,
		MAXIMIZE,
		CLOSE,

	};

	struct hit_area {

		uint64_t id = 0;
		math::rect area;
		zone kind = zone::CLIENT;

	};

	struct log_entry {

		link::note kind = link::note::INFO;
		staple::text words;
		double at = 0.0;

	};

	constexpr int32_t widget_room = 4096;

	constexpr int32_t recent_room = 10;

	constexpr int32_t log_room = 400;

	constexpr float header_height = 40.0f;

	constexpr float footer_height = 26.0f;

	constexpr float corner = 4.0f;

	uint64_t make_id ( const char* name );

	uint64_t mix_id ( uint64_t base_id, uint64_t value );

	class studio {

	public:

		bool setup ( optics::gpu* device );

		void shutdown ( );

		void resize ( int32_t pixel_width, int32_t pixel_height, float scale );

		void frame ( double now );

		wish take_wish ( );

		zone hit_test ( math::vec2 at ) const;

		bool open_path ( const wchar_t* path );

		void file_picked ( const wchar_t* path );

		void path_picked ( const wchar_t* path );

		double next_wake ( double now ) const;

		bool needs_frame ( ) const;

		void lost_device ( );

		void mouse_move ( math::vec2 at );

		void mouse_button ( bool down );

		void mouse_double ( );

		void mouse_leave ( );

		void wheel ( float steps );

		void key_down ( uint32_t code );

		void key_up ( uint32_t code );

		void typed_char ( wchar_t value );

		void modifiers ( bool shift_down, bool control_down, bool alt_down );

		void focus_lost ( );

		link::widget& state ( uint64_t id );

		bool interact ( uint64_t id, math::rect area, link::widget& item, zone kind = zone::CLIENT );

		bool over ( math::rect area ) const;

		void scroll_region ( uint64_t id, math::rect area );

		float take_wheel ( uint64_t id );

		void tip ( uint64_t id, const wchar_t* text, math::rect anchor );

		bool icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text, zone kind = zone::CLIENT );

		bool button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary );

		bool text_field ( uint64_t id, link::field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, optics::font role );

		void set_field_text ( link::field& value, const wchar_t* text );

		void focus_field ( uint64_t id, link::field& value, bool select );

		bool edit_keys ( link::field& value, uint32_t code );

		void field_erase ( link::field& value, int32_t from, int32_t to );

		void field_insert ( link::field& value, const wchar_t* text );

		float field_width ( const link::field& value, int32_t count, optics::font role );

		int32_t field_index ( const link::field& value, float local, optics::font role );

		bool chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled );

		float chip_width ( const wchar_t* label );

		int32_t list ( const char* name, math::rect area, link::scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled );

		void scrollbar ( uint64_t id, math::rect track, link::scroller& item, float content, float page );

		bool splitter ( uint64_t id, math::rect area, bool vertical );

		void settle_scroll ( link::scroller& item, float limit, float unit );

		optics::color ink ( link::tone value ) const;

		void log ( link::note kind, const wchar_t* text );

		void remember_recent ( const wchar_t* path );

		const wchar_t* argument ( const wchar_t* name ) const;

		void ask_file ( const wchar_t* filter );

		void ask_pick ( wish kind, const wchar_t* filter );

		void handle_keys ( );

		bool run_shortcut ( uint32_t code );

		void draw_header ( );

		void draw_footer ( );

		void draw_mark ( math::vec2 center, float size );

		void draw_cut ( math::vec2 from, math::vec2 to, optics::color tint );

		void draw_log ( math::rect area );

		void draw_tip ( );

		void draw_body ( );

		void begin_input ( );

		void end_input ( );

		void load_settings ( );

		void save_settings ( );

		void set_theme ( bool use_light );

		optics::gpu* gpu = nullptr;
		optics::canvas canvas;
		bridge* host_link = nullptr;
		browser::browser* viewer = nullptr;
		void* window = nullptr;
		palette colors;
		bool light = false;
		float dpi = 1.0f;
		int32_t width = 0;
		int32_t height = 0;
		float w = 0.0f;
		float h = 0.0f;
		bool maximized = false;
		bool fullscreen = false;
		math::vec2 mouse;
		math::vec2 press_at;
		bool mouse_down = false;
		bool press_event = false;
		bool release_event = false;
		bool double_event = false;
		bool mouse_inside = false;
		bool shift = false;
		bool control = false;
		bool alt = false;
		bool keys_held [ 256 ] = { };
		staple::list < uint32_t > pressed_keys;
		staple::list < wchar_t > typed;
		float wheel_steps = 0.0f;
		uint64_t hot = 0;
		uint64_t active_id = 0;
		uint64_t clicked_id = 0;
		uint64_t scroll_hot = 0;
		staple::list < hit_area > hits;
		staple::list < hit_area > next_hits;
		staple::list < hit_area > scrolls;
		staple::list < hit_area > next_scrolls;
		link::widget widgets [ widget_room ];
		uint32_t frame_index = 1;
		uint64_t focus_id = 0;
		link::field* focused_field = nullptr;
		bool focus_drawn = false;
		bool field_submit = false;
		double caret_time = 0.0;
		uint64_t tip_id = 0;
		uint64_t tip_candidate = 0;
		const wchar_t* tip_candidate_text = nullptr;
		math::rect tip_candidate_anchor;
		staple::text tip_text;
		math::rect tip_anchor;
		double tip_since = 0.0;
		link::pointer wanted_cursor = link::pointer::ARROW;
		int32_t pending = 3;
		wish wanted = wish::NONE;
		staple::text file_filter;
		staple::list < log_entry > logs;
		bool log_open = false;
		link::scroller log_scroll;
		status_line notice;
		link::note notice_kind = link::note::INFO;
		staple::list < staple::text > recents;
		bool persist = true;
		bool fixed_step = false;
		double clock = 0.0;
		uint32_t picture_stamp = 0;
		staple::text archive_name;
		math::rect header_area;
		math::rect body_area;
		math::rect footer_area;

	};

}