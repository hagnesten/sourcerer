#include "frame/bridge/bridge.h"
#include "staple/utility/utility.h"
#include "staple/list/list.h"

uint32_t frame::bridge::version ( ) const {

	return link::api_version;

}

link::painter& frame::bridge::paint ( ) {

	return *this;

}

const link::input& frame::bridge::now ( ) const {

	live.mouse = owner.mouse;
	live.press_at = owner.press_at;
	live.mouse_down = owner.mouse_down;
	live.press_event = owner.press_event;
	live.mouse_inside = owner.mouse_inside;
	live.shift = owner.shift;
	live.control = owner.control;
	live.alt = owner.alt;
	live.active_id = owner.active_id;
	live.clock = owner.clock;
	live.dpi = owner.dpi;
	live.held = owner.keys_held;

	return live;

}

optics::color frame::bridge::ink ( link::tone value ) const {

	return owner.ink ( value );

}

link::widget& frame::bridge::state ( uint64_t id ) {

	return owner.state ( id );

}

bool frame::bridge::interact ( uint64_t id, math::rect area, link::widget& item ) {

	return owner.interact ( id, area, item );

}

bool frame::bridge::over ( math::rect area ) const {

	return owner.over ( area );

}

void frame::bridge::scroll_region ( uint64_t id, math::rect area ) {

	owner.scroll_region ( id, area );

}

float frame::bridge::take_wheel ( uint64_t id ) {

	return owner.take_wheel ( id );

}

void frame::bridge::tip ( uint64_t id, const wchar_t* text, math::rect anchor ) {

	owner.tip ( id, text, anchor );

}

bool frame::bridge::icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text ) {

	return owner.icon_button ( id, center, size, glyph, glyph_size, text );

}

bool frame::bridge::button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) {

	return owner.button ( id, area, label, glyph, primary );

}

bool frame::bridge::text_field ( uint64_t id, link::field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, optics::font role ) {

	return owner.text_field ( id, value, area, placeholder, glyph, role );

}

void frame::bridge::set_field_text ( link::field& value, const wchar_t* text ) {

	owner.set_field_text ( value, text );

}

bool frame::bridge::focused ( const link::field& value ) const {

	return owner.focused_field == &value;

}

void frame::bridge::focus ( uint64_t id, link::field& value, bool select ) {

	owner.focus_field ( id, value, select );

}

bool frame::bridge::editing ( ) const {

	return owner.focused_field != nullptr;

}

bool frame::bridge::chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) {

	return owner.chip ( id, area, label, picked, enabled );

}

float frame::bridge::chip_width ( const wchar_t* label ) {

	return owner.chip_width ( label );

}

int32_t frame::bridge::list ( const char* name, math::rect area, link::scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) {

	return owner.list ( name, area, scroll, total, first, shift, doubled );

}

void frame::bridge::scrollbar ( uint64_t id, math::rect track, link::scroller& item, float content, float page ) {

	owner.scrollbar ( id, track, item, content, page );

}

bool frame::bridge::splitter ( uint64_t id, math::rect area, bool vertical ) {

	return owner.splitter ( id, area, vertical );

}

void frame::bridge::cursor ( link::pointer kind ) {

	owner.wanted_cursor = kind;

}

void frame::bridge::redraw ( int32_t frames ) {

	owner.pending = staple::max ( owner.pending, frames );

}

void frame::bridge::ask ( link::request kind, const wchar_t* filter ) {

	if ( kind == link::request::FULLSCREEN )
		owner.wanted = wish::FULLSCREEN;
	else if ( kind == link::request::WINDOWED )
		owner.wanted = wish::WINDOWED;
	else if ( kind == link::request::OPEN_FILE )
		owner.ask_file ( filter );
	else if ( kind == link::request::PICK_FILE )
		owner.ask_pick ( wish::PICK_FILE, filter );
	else if ( kind == link::request::PICK_FOLDER )
		owner.ask_pick ( wish::PICK_FOLDER, filter );

}

void frame::bridge::log ( link::note kind, const wchar_t* text ) {

	owner.log ( kind, text );

}

void frame::bridge::remember_recent ( const wchar_t* path ) {

	owner.remember_recent ( path );

}

bool frame::bridge::binary_loaded ( ) const {

	return false;

}

void frame::bridge::show ( link::tool& ) {

	owner.pending = staple::max ( owner.pending, 2 );

}

bool frame::bridge::shown ( const link::tool& ) const {

	return true;

}

void* frame::bridge::service ( const wchar_t* ) {

	return nullptr;

}

const wchar_t* frame::bridge::argument ( const wchar_t* name ) const {

	return owner.argument ( name );

}

bool frame::bridge::scene_ready ( ) const {

	return owner.gpu && owner.gpu->scene_ready ( );

}

bool frame::bridge::scene_claim ( const void* who ) {

	if ( scene_owner == who )
		return false;

	scene_owner = who;

	return true;

}

void frame::bridge::scene_size ( int32_t, int32_t ) {

}

bool frame::bridge::scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) {

	return owner.gpu && owner.gpu->scene_mesh ( vertices, vertex_count, indices, index_count );

}

bool frame::bridge::scene_texture ( int32_t slot, const uint8_t* data, int32_t width, int32_t height, int32_t format ) {

	return owner.gpu && owner.gpu->scene_texture ( slot, data, width, height, format );

}

void frame::bridge::scene_forget_textures ( ) {

	if ( owner.gpu )
		owner.gpu->scene_forget_textures ( );

}

void frame::bridge::scene_parts ( const int32_t* parts, int32_t count ) {

	if ( owner.gpu )
		owner.gpu->scene_parts ( parts, count );

}

bool frame::bridge::scene_lines ( const float* vertices, int32_t count ) {

	return owner.gpu && owner.gpu->scene_lines ( vertices, count );

}

bool frame::bridge::scene_update_vertices ( const float* vertices, int32_t count ) {

	return owner.gpu && owner.gpu->scene_update_vertices ( vertices, count );

}

bool frame::bridge::scene_render ( const float* matrix, const float* light, const float* eye, int32_t width, int32_t height, optics::color background ) {

	return owner.gpu && owner.gpu->scene_render ( matrix, light, eye, width, height, background );

}

void frame::bridge::scene_mode ( link::scene_view mode ) {

	if ( owner.gpu )
		owner.gpu->scene_mode ( static_cast < optics::scene_view > ( mode ) );

}

void frame::bridge::scene_material_flags ( int32_t material, int32_t flags ) {

	if ( owner.gpu )
		owner.gpu->scene_material_flags ( material, flags );

}

void frame::bridge::scene_material_illum ( int32_t material, const float* values ) {

	if ( owner.gpu )
		owner.gpu->scene_material_illum ( material, values );

}

void frame::bridge::scene_stage ( bool floor, const float* center, float half, optics::color tint, bool transparent ) {

	if ( owner.gpu )
		owner.gpu->scene_stage ( floor, center, half, tint, transparent );

}

void frame::bridge::scene_holo ( const float* palette ) {

	if ( owner.gpu )
		owner.gpu->scene_holo ( palette );

}

void frame::bridge::scene_shadow_bounds ( const float* center, float radius, bool enabled ) {

	if ( owner.gpu )
		owner.gpu->scene_shadow_bounds ( center, radius, enabled );

}

void frame::bridge::scene_show_mesh ( bool shown_mesh ) {

	if ( owner.gpu )
		owner.gpu->scene_show_mesh ( shown_mesh );

}

bool frame::bridge::particle_texture ( int32_t slot, const uint8_t* data, int32_t width, int32_t height, int32_t format ) {

	return owner.gpu && owner.gpu->particle_texture ( slot, data, width, height, format );

}

bool frame::bridge::particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) {

	return owner.gpu && owner.gpu->particle_upload ( vertices, count, batches, batch_count );

}

bool frame::bridge::picture_upload ( const uint8_t* bgra, int32_t width, int32_t height ) {

	owner.picture_stamp++;

	return owner.gpu && owner.gpu->picture_upload ( bgra, width, height );

}

void frame::bridge::picture_forget ( ) {

	owner.picture_stamp++;

	if ( owner.gpu )
		owner.gpu->picture_forget ( );

}

uint32_t frame::bridge::picture_stamp ( ) const {

	return owner.picture_stamp;

}

bool frame::bridge::scene_read ( uint8_t* bgra, int32_t room, int32_t& width, int32_t& height ) {

	staple::list < uint8_t > pixels;

	width = 0;
	height = 0;

	if ( !owner.gpu || !owner.gpu->scene_read ( pixels, width, height ) || !bgra || room < pixels.count ( ) )
		return false;

	for ( int32_t i = 0; i < pixels.count ( ); i++ )
		bgra [ i ] = pixels [ static_cast < size_t > ( i ) ];

	return true;

}

float frame::bridge::text ( const wchar_t* value, optics::font role, math::vec2 at, optics::color tint, optics::align placement, float max_width ) {

	return owner.canvas.text ( value, role, at, tint, placement, max_width );

}

float frame::bridge::measure ( const wchar_t* value, optics::font role ) {

	return owner.canvas.measure ( value, role );

}

float frame::bridge::paragraph ( const wchar_t* value, optics::font role, math::vec2 at, float width, optics::color tint ) {

	return owner.canvas.paragraph ( value, role, at, width, tint );

}

void frame::bridge::fill ( math::rect area, float radius, optics::color tint ) {

	owner.canvas.fill ( area, radius, tint );

}

void frame::bridge::outline ( math::rect area, float radius, optics::color inside, float width, optics::color border ) {

	owner.canvas.outline ( area, radius, inside, width, border );

}

void frame::bridge::icon ( uint32_t code, math::vec2 center, float size, optics::color tint ) {

	owner.canvas.icon ( code, center, size, tint );

}

void frame::bridge::circle ( math::vec2 center, float radius, optics::color tint ) {

	owner.canvas.circle ( center, radius, tint );

}

void frame::bridge::ring ( math::vec2 center, float radius, float width, float start, float sweep, optics::color tint ) {

	owner.canvas.ring ( center, radius, width, start, sweep, tint );

}

void frame::bridge::push_clip ( math::rect area ) {

	owner.canvas.push_clip ( area );

}

void frame::bridge::pop_clip ( ) {

	owner.canvas.pop_clip ( );

}

void frame::bridge::push_alpha ( float alpha ) {

	owner.canvas.push_alpha ( alpha );

}

void frame::bridge::pop ( ) {

	owner.canvas.pop ( );

}

void frame::bridge::scene ( math::rect area, float radius, float alpha ) {

	owner.canvas.scene ( area, radius, alpha );

}

void frame::bridge::picture ( math::rect area, math::rect uv, bool sharp, float light, float dark ) {

	owner.canvas.picture ( area, uv, sharp, light, dark );

}