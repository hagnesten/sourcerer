#include "frame/studio/studio.h"
#include "frame/bridge/bridge.h"
#include "browser/core/core.h"
#include "machine/keys/keys.h"
#include "machine/process/process.h"
#include "staple/strings/strings.h"
#include "staple/utility/utility.h"

uint64_t frame::make_id ( const char* name ) {

	uint64_t value = 0xCBF29CE484222325ull;

	for ( int32_t i = 0; name && name [ i ]; i++ ) {

		value ^= static_cast < uint8_t > ( name [ i ] );
		value *= 0x100000001B3ull;

	}

	return value ? value : 1;

}

uint64_t frame::mix_id ( uint64_t base_id, uint64_t value ) {

	uint64_t mixed = base_id ^ ( value + 0x9E3779B97F4A7C15ull + ( base_id << 6 ) + ( base_id >> 2 ) );

	return mixed ? mixed : 1;

}

bool frame::studio::setup ( optics::gpu* device ) {

	gpu = device;
	colors = light ? light_palette ( ) : dark_palette ( );
	host_link = new bridge ( *this );
	viewer = new browser::browser ( );
	viewer->attach ( *host_link );
	load_settings ( );
	colors = light ? light_palette ( ) : dark_palette ( );
	pending = 3;

	return true;

}

void frame::studio::shutdown ( ) {

	if ( viewer ) {

		viewer->detach ( );
		delete viewer;
		viewer = nullptr;

	}

	delete host_link;
	host_link = nullptr;

}

void frame::studio::resize ( int32_t pixel_width, int32_t pixel_height, float scale ) {

	width = staple::max ( pixel_width, 1 );
	height = staple::max ( pixel_height, 1 );
	dpi = scale > 0.1f ? scale : 1.0f;
	w = static_cast < float > ( width ) / dpi;
	h = static_cast < float > ( height ) / dpi;
	pending = staple::max ( pending, 3 );

}

void frame::studio::set_theme ( bool use_light ) {

	light = use_light;
	colors = light ? light_palette ( ) : dark_palette ( );
	pending = staple::max ( pending, 3 );
	save_settings ( );

}

optics::color frame::studio::ink ( link::tone value ) const {

	int32_t index = static_cast < int32_t > ( value );

	return index >= 0 && index < tone_count ? colors.tones [ index ] : colors.tones [ static_cast < int32_t > ( link::tone::INK ) ];

}

void frame::studio::frame ( double now ) {

	clock = now;
	frame_index++;
	wanted_cursor = link::pointer::ARROW;
	begin_input ( );
	handle_keys ( );

	math::rect whole ( 0.0f, 0.0f, w, h );

	header_area = fullscreen ? math::rect ( 0.0f, 0.0f, w, 0.0f ) : math::rect ( 0.0f, 0.0f, w, header_height );
	footer_area = fullscreen ? math::rect ( 0.0f, h, w, 0.0f ) : math::rect ( 0.0f, h - footer_height, w, footer_height );
	body_area = math::rect ( 0.0f, header_area.bottom ( ), w, footer_area.y - header_area.bottom ( ) );

	canvas.begin ( gpu, dpi, math::vec2 ( 0.0f, 0.0f ), static_cast < float > ( clock ) );
	canvas.fill ( whole, 0.0f, ink ( link::tone::BASE ) );

	if ( viewer && viewer->fullscreen ( ) ) {

		viewer->draw_fullscreen ( whole );

	} else {

		draw_body ( );
		draw_footer ( );
		draw_header ( );

	}

	draw_tip ( );

	if ( focus_id && !focus_drawn ) {

		focus_id = 0;
		focused_field = nullptr;

	}

	focus_drawn = false;
	end_input ( );
	gpu->next_frame ( );
	gpu->prepare ( width, height );

	if ( viewer && viewer->wants_scene ( ) )
		viewer->render_scene ( );

	gpu->draw ( canvas, gpu->chrome, nullptr, true, ink ( link::tone::BASE ) );

	if ( pending > 0 )
		pending--;

}

void frame::studio::draw_body ( ) {

	math::rect area = body_area;

	if ( log_open ) {

		float log_h = staple::min ( 220.0f, area.h * 0.45f );
		math::rect log_area ( area.x, area.bottom ( ) - log_h, area.w, log_h );

		area.h -= log_h;
		draw_log ( log_area );

	}

	if ( viewer ) {

		canvas.push_clip ( area );
		viewer->draw ( area );
		canvas.pop_clip ( );

	}

}

void frame::studio::begin_input ( ) {

	hot = 0;
	scroll_hot = 0;

	for ( int32_t i = hits.count ( ) - 1; i >= 0 && mouse_inside; i-- ) {

		if ( hits [ static_cast < size_t > ( i ) ].area.contains ( mouse ) ) {

			hot = hits [ static_cast < size_t > ( i ) ].id;
			break;

		}

	}

	for ( int32_t i = scrolls.count ( ) - 1; i >= 0 && mouse_inside; i-- ) {

		if ( scrolls [ static_cast < size_t > ( i ) ].area.contains ( mouse ) ) {

			scroll_hot = scrolls [ static_cast < size_t > ( i ) ].id;
			break;

		}

	}

	if ( press_event ) {

		active_id = hot;

		if ( focus_id && hot != focus_id ) {

			focus_id = 0;
			focused_field = nullptr;

		}

	}

	clicked_id = release_event && active_id && active_id == hot ? hot : 0;

	if ( tip_candidate != tip_id ) {

		tip_id = tip_candidate;
		tip_since = clock;

	}

	tip_candidate = 0;

}

void frame::studio::end_input ( ) {

	hits.swap ( next_hits );
	next_hits.clear ( );
	scrolls.swap ( next_scrolls );
	next_scrolls.clear ( );

	if ( release_event )
		active_id = 0;

	press_event = false;
	release_event = false;
	double_event = false;
	wheel_steps = 0.0f;
	typed.clear ( );
	pressed_keys.clear ( );

}

frame::wish frame::studio::take_wish ( ) {

	wish value = wanted;

	wanted = wish::NONE;

	return value;

}

frame::zone frame::studio::hit_test ( math::vec2 at ) const {

	if ( fullscreen )
		return zone::CLIENT;

	for ( int32_t i = hits.count ( ) - 1; i >= 0; i-- ) {

		const hit_area& item = hits [ static_cast < size_t > ( i ) ];

		if ( item.area.contains ( at ) )
			return item.kind;

	}

	return header_area.contains ( at ) ? zone::CAPTION : zone::CLIENT;

}

bool frame::studio::open_path ( const wchar_t* path ) {

	if ( !viewer || !path || !path [ 0 ] )
		return false;

	if ( !viewer->claims ( path ) ) {

		log ( link::note::WARN, L"That file is not an archive Sourcerer can open." );

		return false;

	}

	bool opened = viewer->open ( path );

	pending = staple::max ( pending, 3 );

	return opened;

}

void frame::studio::file_picked ( const wchar_t* path ) {

	open_path ( path );

}

void frame::studio::path_picked ( const wchar_t* path ) {

	if ( viewer && path && path [ 0 ] )
		viewer->path_chosen ( path );

	pending = staple::max ( pending, 3 );

}

void frame::studio::ask_file ( const wchar_t* filter ) {

	file_filter.set ( filter ? filter : L"" );
	wanted = wish::OPEN_FILE;

}

void frame::studio::ask_pick ( wish kind, const wchar_t* filter ) {

	file_filter.set ( filter ? filter : L"" );
	wanted = kind;

}

double frame::studio::next_wake ( double now ) const {

	double soonest = -1.0;
	auto consider = [ & ] ( double value ) {

		if ( value >= 0.0 && ( soonest < 0.0 || value < soonest ) )
			soonest = value;

	};

	if ( viewer ) {

		double asked = viewer->wake ( now );

		if ( asked >= 0.0 )
			consider ( now + asked );

	}

	if ( focused_field )
		consider ( now + 0.25 );

	if ( tip_id && now - tip_since < 0.6 )
		consider ( tip_since + 0.6 );

	double left = notice.remaining ( now );

	if ( left > 0.0 )
		consider ( now + staple::min ( left, 0.05 ) );

	return soonest;

}

bool frame::studio::needs_frame ( ) const {

	return pending > 0 || mouse_down;

}

void frame::studio::lost_device ( ) {

	if ( viewer )
		viewer->lost_device ( );

	pending = staple::max ( pending, 3 );

}

void frame::studio::mouse_move ( math::vec2 at ) {

	mouse = at;
	mouse_inside = true;
	pending = staple::max ( pending, 2 );

}

void frame::studio::mouse_button ( bool down ) {

	if ( down && !mouse_down ) {

		press_event = true;
		press_at = mouse;

	}

	if ( !down && mouse_down )
		release_event = true;

	mouse_down = down;
	pending = staple::max ( pending, 2 );

}

void frame::studio::mouse_double ( ) {

	double_event = true;
	press_event = true;
	press_at = mouse;
	mouse_down = true;
	pending = staple::max ( pending, 2 );

}

void frame::studio::mouse_leave ( ) {

	mouse_inside = false;
	pending = staple::max ( pending, 2 );

}

void frame::studio::wheel ( float steps ) {

	wheel_steps += steps;
	pending = staple::max ( pending, 2 );

}

void frame::studio::key_down ( uint32_t code ) {

	if ( code < 256 )
		keys_held [ code ] = true;

	pressed_keys.push ( code );
	pending = staple::max ( pending, 2 );

}

void frame::studio::key_up ( uint32_t code ) {

	if ( code < 256 )
		keys_held [ code ] = false;

	pending = staple::max ( pending, 2 );

}

void frame::studio::typed_char ( wchar_t value ) {

	typed.push ( value );
	pending = staple::max ( pending, 2 );

}

void frame::studio::modifiers ( bool shift_down, bool control_down, bool alt_down ) {

	shift = shift_down;
	control = control_down;
	alt = alt_down;

}

void frame::studio::focus_lost ( ) {

	for ( bool& held : keys_held )
		held = false;

	shift = false;
	control = false;
	alt = false;
	pending = staple::max ( pending, 2 );

}

void frame::studio::handle_keys ( ) {

	field_submit = false;

	if ( focused_field ) {

		for ( wchar_t value : typed ) {

			if ( value >= 32 && value != 127 && !control ) {

				wchar_t single [ 2 ] = { value, 0 };

				field_insert ( *focused_field, single );
				caret_time = clock;

			}

		}

	} else if ( viewer ) {

		for ( wchar_t value : typed )
			viewer->typed ( value );

	}

	for ( uint32_t code : pressed_keys ) {

		if ( focused_field && edit_keys ( *focused_field, code ) ) {

			caret_time = clock;

			continue;

		}

		if ( run_shortcut ( code ) )
			continue;

		if ( viewer )
			viewer->key ( code );

	}

}

bool frame::studio::run_shortcut ( uint32_t code ) {

	if ( control && !alt && code == 'O' ) {

		if ( viewer )
			viewer->run ( browser::command_open );

		return true;

	}

	if ( control && !alt && code == 'L' ) {

		log_open = !log_open;
		pending = staple::max ( pending, 2 );

		return true;

	}

	if ( control && shift && code == 'T' ) {

		set_theme ( !light );

		return true;

	}

	if ( code == keys::ESCAPE && log_open && !focused_field ) {

		log_open = false;
		pending = staple::max ( pending, 2 );

		return true;

	}

	return false;

}

void frame::studio::log ( link::note kind, const wchar_t* text ) {

	if ( !text || !text [ 0 ] )
		return;

	if ( logs.count ( ) >= log_room )
		logs.remove_at ( 0 );

	log_entry& entry = logs.emplace ( );

	entry.kind = kind;
	entry.words.set ( text );
	entry.at = clock;
	notice.set ( text );
	notice.at = clock;
	notice_kind = kind;
	log_scroll.target = 1.0e9f;
	pending = staple::max ( pending, 2 );

}

void frame::studio::remember_recent ( const wchar_t* path ) {

	if ( !path || !path [ 0 ] )
		return;

	for ( int32_t i = recents.count ( ) - 1; i >= 0; i-- )
		if ( staple::compare_folded ( recents [ static_cast < size_t > ( i ) ].get ( ), path ) == 0 )
			recents.remove_at ( static_cast < size_t > ( i ) );

	recents.insert ( 0, staple::text ( path ) );

	while ( recents.count ( ) > recent_room )
		recents.pop ( );

	const wchar_t* name = path;

	for ( int32_t i = 0; path [ i ]; i++ )
		if ( path [ i ] == L'\\' || path [ i ] == L'/' )
			name = path + i + 1;

	archive_name.set ( name );
	save_settings ( );

}

const wchar_t* frame::studio::argument ( const wchar_t* name ) const {

	wchar_t** values = nullptr;
	int32_t count = machine::arguments ( values );

	for ( int32_t i = 1; values && i + 1 < count; i++ )
		if ( staple::same_text ( values [ i ], name ) )
			return values [ i + 1 ];

	return nullptr;

}