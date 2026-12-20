#include "browser/views/finish/finish.h"
#include "browser/tools/finish/finish.h"
#include "browser/views/browser/browser.h"
#include "frame/style/icons/icons.h"
#include "staple/strings/strings.h"
#include "staple/math/math.h"

void browser::browser::draw_finish_panel ( float left, float right, float& y ) {

	if ( assets_skin < 0 || assets_skins.empty ( ) )
		return;

	link::painter& c = paint ( );
	float row_h = metric::list_row;
	float chip_h = metric::field - 4.0f;
	staple::writer title;

	c.text ( L"Finish", optics::font::SMALL_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	y += row_h + 2.0f;

	title.add ( L"Wear " ).fixed ( assets_finish_wear, 3 ).add ( L"  \x00B7  " ).add ( finish_wear_name ( assets_finish_wear ) );
	c.text ( title.text ( ), optics::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), optics::align::LEFT, right - left );
	y += row_h;

	math::rect track ( left + finish_knob_radius, y + row_h * 0.5f - finish_track_height * 0.5f, right - left - finish_knob_radius * 2.0f, finish_track_height );
	math::rect grab ( left, y, right - left, row_h );
	uint64_t track_id = make_id ( "finish_wear" );
	widget& knob = state ( track_id );

	interact ( track_id, grab, knob );

	if ( active_id ( ) == track_id && mouse_down && track.w > 1.0f ) {

		float wanted = staple::clamp ( ( mouse.x - track.x ) / track.w, assets_finish_low, assets_finish_high );

		if ( wanted != assets_finish_wear ) {

			assets_finish_wear = wanted;
			assets_finish_dirty = true;

		}

	}

	if ( knob.hover > 0.5f || active_id ( ) == track_id )
		cursor ( link::pointer::SIZE_WE );

	float knob_x = track.x + track.w * assets_finish_wear;

	c.fill ( track, finish_track_height * 0.5f, ink ( tone::SUNKEN ) );

	if ( assets_finish_low > 0.0f )
		c.fill ( math::rect ( track.x, track.y, track.w * assets_finish_low, track.h ), finish_track_height * 0.5f, ink ( tone::LINE ) );

	if ( assets_finish_high < 1.0f )
		c.fill ( math::rect ( track.x + track.w * assets_finish_high, track.y, track.w * ( 1.0f - assets_finish_high ), track.h ), finish_track_height * 0.5f, ink ( tone::LINE ) );

	for ( int32_t i = 0; i + 1 < finish_wear_count; i++ )
		c.fill ( math::rect ( track.x + track.w * finish_wear_edges [ i ] - 0.5f, track.y - 2.0f, 1.0f, track.h + 4.0f ), 0.0f, ink ( tone::LINE_STRONG ) );

	c.fill ( math::rect ( track.x, track.y, knob_x - track.x, track.h ), finish_track_height * 0.5f, ink ( tone::ACCENT ) );
	c.circle ( math::vec2 ( knob_x, track.center ( ).y ), finish_knob_radius, ink ( knob.hover > 0.5f || active_id ( ) == track_id ? tone::INK : tone::INK_SOFT ) );
	y += row_h + 4.0f;

	float x = left;
	float cy = y + chip_h * 0.5f;

	c.text ( L"Seed", optics::font::SMALL, math::vec2 ( x, cy ), ink ( tone::INK ) );
	x += c.measure ( L"Seed", optics::font::SMALL ) + 8.0f;

	if ( !focused ( assets_seed_field ) && staple::text_length ( assets_seed_field.text ) == 0 )
		set_field_text ( assets_seed_field, staple::writer ( ).number ( assets_finish_seed ).text ( ) );

	text_field ( make_id ( "finish_seed_field" ), assets_seed_field, math::rect ( x, y, finish_seed_width, metric::field ), L"0", 0, optics::font::MONO );

	if ( assets_seed_field.revision != assets_seed_revision ) {

		int64_t typed = 0;

		assets_seed_revision = assets_seed_field.revision;

		if ( staple::parse_integer ( assets_seed_field.text, typed ) && typed != assets_finish_seed ) {

			assets_finish_seed = static_cast < int32_t > ( staple::clamp ( typed, 0ll, static_cast < int64_t > ( finish_seed_limit ) ) );
			assets_finish_dirty = true;

		}

	}

	x += finish_seed_width + 4.0f + assets_tool_button * 0.5f;

	int32_t step = 0;

	if ( icon_button ( make_id ( "finish_seed_down" ), math::vec2 ( x, y + metric::field * 0.5f ), assets_tool_button, icons::REMOVE, 10.0f, L"Previous seed" ) )
		step = -1;

	x += assets_tool_button;

	if ( icon_button ( make_id ( "finish_seed_up" ), math::vec2 ( x, y + metric::field * 0.5f ), assets_tool_button, icons::ADD, 10.0f, L"Next seed" ) )
		step = 1;

	x += assets_tool_button;

	if ( icon_button ( make_id ( "finish_seed_random" ), math::vec2 ( x, y + metric::field * 0.5f ), assets_tool_button, icons::REFRESH, 10.0f, L"Random seed" ) )
		step = 1 + static_cast < int32_t > ( ( clock * 7919.0 ) ) % finish_seed_limit;

	if ( step ) {

		assets_finish_seed = ( ( assets_finish_seed + step ) % ( finish_seed_limit + 1 ) + finish_seed_limit + 1 ) % ( finish_seed_limit + 1 );
		set_field_text ( assets_seed_field, staple::writer ( ).number ( assets_finish_seed ).text ( ) );
		assets_seed_revision = assets_seed_field.revision;
		assets_finish_dirty = true;

	}

	y += metric::field + 4.0f;

	if ( !finish_seeded_style ( assets_finish_style ) ) {

		c.text ( L"This finish is placed the same way on every seed", optics::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), optics::align::LEFT, right - left );
		y += row_h;

	}

	y += 10.0f;

}