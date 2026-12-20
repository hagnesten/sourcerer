#include "browser/views/particles/particles.h"
#include "browser/views/browser/browser.h"
#include "browser/views/model/model.h"
#include "browser/tools/particles/particles.h"
#include "frame/style/icons/icons.h"
#include "staple/math/math.h"
#include "staple/utility/utility.h"

const wchar_t* const browser::particle_section_titles [ 4 ] = { L"Emitters", L"Initializers", L"Operators", L"Renderers" };

const wchar_t* const browser::particle_blend_names [ 3 ] = { L"alpha", L"additive", L"modulate" };

void browser::browser::draw_particle_view ( math::rect body ) {

	link::painter& c = paint ( );
	math::rect bar ( body.x, body.y, body.w, metric::field + 8.0f );
	math::rect view ( body.x, bar.bottom ( ), body.w, body.bottom ( ) - bar.bottom ( ) );
	float cy = bar.center ( ).y;
	float x = bar.x + 10.0f + assets_tool_button * 0.5f;

	c.fill ( bar, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( icon_button ( make_id ( "particle_play" ), math::vec2 ( x, cy ), assets_tool_button, assets_player.playing ? icons::PAUSE : icons::PLAY, 11.0f, assets_player.playing ? L"Pause" : L"Play" ) ) {

		assets_player.playing = !assets_player.playing;
		assets_player.clock = 0.0;

	}

	x += assets_tool_button;

	if ( icon_button ( make_id ( "particle_restart" ), math::vec2 ( x, cy ), assets_tool_button, icons::BACK, 11.0f, L"Restart" ) )
		assets_stage.restart ( assets_particles, assets_player );

	x += assets_tool_button;

	if ( icon_button ( make_id ( "particle_slower" ), math::vec2 ( x, cy ), assets_tool_button, icons::REMOVE, 10.0f, L"Slower" ) )
		assets_player.speed = staple::max ( assets_player.speed / stage::particle_speed_rate, 0.05f );

	x += assets_tool_button * 0.5f + 4.0f;
	x += c.text ( staple::writer ( ).fixed ( assets_player.speed, 2 ).add ( L"\x00D7" ).text ( ), optics::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_SOFT ) ) + 4.0f + assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "particle_faster" ), math::vec2 ( x, cy ), assets_tool_button, icons::ADD, 10.0f, L"Faster" ) )
		assets_player.speed = staple::min ( assets_player.speed * stage::particle_speed_rate, 8.0f );

	x += assets_tool_button * 0.5f + 12.0f;

	float right = bar.right ( ) - 6.0f - assets_tool_button * 0.5f;

	if ( icon_button ( make_id ( "particle_fullscreen" ), math::vec2 ( right, cy ), assets_tool_button, assets_fullscreen ? icons::BACK_TO_WINDOW : icons::FULL_SCREEN, 12.0f, assets_fullscreen ? L"Exit fullscreen (Esc)" : L"Fullscreen" ) ) {

		assets_fullscreen = !assets_fullscreen;
		ask ( assets_fullscreen ? link::request::FULLSCREEN : link::request::WINDOWED );

	}

	right -= assets_tool_button;

	if ( assets_particle_panel )
		c.fill ( math::rect ( right - assets_tool_button * 0.5f, cy - assets_tool_button * 0.5f, assets_tool_button, assets_tool_button ), metric::radius, ink ( tone::SELECT ) );

	if ( icon_button ( make_id ( "particle_panel" ), math::vec2 ( right, cy ), assets_tool_button, icons::LAYERS, 12.0f, assets_particle_panel ? L"Hide the system's modules" : L"Show the system's modules" ) )
		assets_particle_panel = !assets_particle_panel;

	right -= assets_tool_button;

	if ( icon_button ( make_id ( "particle_kiln" ), math::vec2 ( right, cy ), assets_tool_button, icons::OPEN_FILE, 12.0f, L"Open in Kiln with the files it uses" ) )
		assets_open_in_kiln ( );

	right -= assets_tool_button;

	if ( icon_button ( make_id ( "particle_text" ), math::vec2 ( right, cy ), assets_tool_button, icons::CODE, 12.0f, L"Edit the KeyValues3 text" ) ) {

		assets_inspect = 2;
		assets_kv3_text = true;
		assets_edit_begin ( );

	}

	services::particle_editing* editing = static_cast < services::particle_editing* > ( owner->service ( services::particle_editor_name ) );

	if ( editing ) {

		right -= assets_tool_button;

		if ( icon_button ( make_id ( "particle_edit" ), math::vec2 ( right, cy ), assets_tool_button, icons::PENCIL, 12.0f, L"Edit in the Particle Editor" ) )
			editing->open_entry ( assets_pick );

	}

	staple::writer status;

	status.fixed ( assets_particles.time, 2 ).add ( L" s, " ).number ( formats::live_particles ( assets_particles ) ).add ( L" particles, " ).number ( assets_particles.instances.count ( ) ).add ( assets_particles.instances.count ( ) == 1 ? L" system" : L" systems" );
	c.text ( status.text ( ), optics::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK_FAINT ), optics::align::LEFT, right - x - assets_tool_button );

	if ( assets_particle_panel && view.w > particle_panel_width * 1.6f ) {

		math::rect panel ( view.right ( ) - particle_panel_width, view.y, particle_panel_width, view.h );

		draw_particle_panel ( panel );
		view.w -= particle_panel_width;

	}

	uint64_t orbit_id = make_id ( "particle_orbit" );
	widget& orbit = state ( orbit_id );

	interact ( orbit_id, view, orbit );
	scroll_region ( orbit_id, view );

	if ( active_id ( ) == orbit_id && mouse_down ) {

		if ( !press_event ) {

			assets_camera.yaw += ( mouse.x - assets_grab.x ) * model_drag_speed;
			assets_camera.pitch = staple::clamp ( assets_camera.pitch + ( mouse.y - assets_grab.y ) * model_drag_speed, -1.5f, 1.5f );

		}

		assets_grab = mouse;

	}

	float wheel = take_wheel ( orbit_id );

	if ( wheel != 0.0f )
		assets_camera.distance = staple::clamp ( assets_camera.distance * math::exp ( -wheel * model_zoom_step ), 2.0f, 100000.0f );

	if ( view.w < 8.0f || view.h < 8.0f )
		return;

	float aspect = view.w / view.h;
	float near_plane = staple::max ( assets_camera.distance * 0.01f, 0.05f );
	float far_plane = assets_camera.distance * 40.0f + 1000.0f;

	optics::orbit_matrix ( assets_camera, aspect, near_plane, far_plane, scene_matrix, scene_eye );
	scene_light [ 0 ] = 0.4f;
	scene_light [ 1 ] = 1.0f;
	scene_light [ 2 ] = 0.3f;
	scene_width = staple::min ( static_cast < int32_t > ( view.w * dpi * 2.0f ), 4096 );
	scene_height = staple::min ( static_cast < int32_t > ( view.h * dpi * 2.0f ), 4096 );
	scene_wanted = true;

	if ( gpu )
		gpu->scene_mode ( link::scene_view::LIT );

	c.scene ( view, 0.0f, 1.0f );

	if ( orbit.hover > 0.01f ) {

		c.push_alpha ( orbit.hover );
		c.text ( L"Drag to turn, scroll to zoom", optics::font::SMALL, math::vec2 ( view.right ( ) - 12.0f, view.bottom ( ) - 14.0f ), ink ( tone::INK_FAINT ), optics::align::RIGHT, view.w - 24.0f );
		c.pop ( );

	}

}

void browser::browser::draw_particle_panel ( math::rect area ) {

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + particle_panel_gap;
	float right = area.right ( ) - particle_panel_gap;
	uint64_t scroll_id = make_id ( "particle_panel_scroll" );

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, 1.0f, area.h ), 0.0f, ink ( tone::LINE ) );
	scroll_region ( scroll_id, area );
	assets_particle_scroll.target = staple::max ( assets_particle_scroll.target - take_wheel ( scroll_id ) * 40.0f, 0.0f );
	assets_particle_scroll.offset += ( assets_particle_scroll.target - assets_particle_scroll.offset ) * 0.35f;
	c.push_clip ( area );

	float y = area.y + 10.0f - assets_particle_scroll.offset;

	if ( assets_particles.entries.empty ( ) ) {

		c.pop_clip ( );

		return;

	}

	const formats::particle_system& system = assets_particles.entries [ 0 ].system;
	const formats::kv3_document& document = system.document;

	auto heading = [ & ] ( const wchar_t* label, int32_t count ) {

		c.text ( staple::writer ( ).add ( label ).add ( L"  " ).number ( count ).text ( ), optics::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
		y += row_h + 2.0f;

	};

	const staple::list < formats::particle_op >* lists [ 3 ] = { &system.emitters, &system.initializers, &system.operators };

	for ( int32_t s = 0; s < 3; s++ ) {

		heading ( particle_section_titles [ s ], lists [ s ]->count ( ) );

		for ( const formats::particle_op& op : *lists [ s ] ) {

			const wchar_t* name = formats::kv3_string ( document, op.node, L"_class" );
			bool known = op.kind != formats::particle_kind::UNKNOWN;

			c.text ( name, optics::font::SMALL, math::vec2 ( left + 8.0f, y + row_h * 0.5f ), known ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), optics::align::LEFT, right - left - ( known ? 8.0f : 96.0f ) );

			if ( !known )
				c.text ( L"not simulated", optics::font::SMALL, math::vec2 ( right, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), optics::align::RIGHT );

			y += row_h;

		}

		y += 10.0f;

	}

	heading ( particle_section_titles [ 3 ], system.renderers.count ( ) );

	for ( int32_t r = 0; r < system.renderers.count ( ); r++ ) {

		const formats::particle_renderer& renderer = system.renderers [ static_cast < size_t > ( r ) ];
		const wchar_t* texture = renderer.texture.get ( );
		const wchar_t* leaf = texture;
		bool loaded = r < assets_particles.entries [ 0 ].slots.count ( ) && assets_particles.entries [ 0 ].slots [ static_cast < size_t > ( r ) ] >= 0;

		for ( const wchar_t* at = texture; at && *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		c.text ( staple::writer ( ).add ( formats::kv3_string ( document, renderer.node, L"_class" ) ).add ( L", " ).add ( particle_blend_names [ static_cast < int32_t > ( renderer.blend ) ] ).text ( ), optics::font::SMALL, math::vec2 ( left + 8.0f, y + row_h * 0.5f ), ink ( tone::INK ), optics::align::LEFT, right - left - 8.0f );
		y += row_h;

		if ( leaf && *leaf ) {

			c.text ( staple::writer ( ).add ( leaf ).add ( loaded ? L"" : L"  (part not on disk)" ).text ( ), optics::font::SMALL, math::vec2 ( left + 16.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), optics::align::LEFT, right - left - 16.0f );
			y += row_h;

		}

	}

	y += 10.0f;
	heading ( L"Children", system.children.count ( ) );

	for ( const formats::particle_child& child : system.children ) {

		const wchar_t* leaf = child.path.get ( );

		for ( const wchar_t* at = child.path.get ( ); at && *at; at++ )
			leaf = *at == L'/' ? at + 1 : leaf;

		staple::writer label;

		label.add ( leaf );

		if ( child.delay > 0.0f )
			label.add ( L"  after " ).fixed ( child.delay, 2 ).add ( L" s" );

		if ( child.end_cap )
			label.add ( L"  end cap" );

		c.text ( label.text ( ), optics::font::SMALL, math::vec2 ( left + 8.0f, y + row_h * 0.5f ), ink ( tone::INK ), optics::align::LEFT, right - left - 8.0f );
		y += row_h;

	}

	y += 10.0f;
	c.text ( staple::writer ( ).add ( L"Up to " ).number ( system.max_particles ).add ( L" particles" ).text ( ), optics::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), optics::align::LEFT, right - left );
	y += row_h + 10.0f;
	c.pop_clip ( );

	float content = y + assets_particle_scroll.offset - area.y;

	assets_particle_scroll.target = staple::min ( assets_particle_scroll.target, staple::max ( content - area.h, 0.0f ) );

}